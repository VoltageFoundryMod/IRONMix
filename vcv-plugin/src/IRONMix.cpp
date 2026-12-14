// IRONMix — VCV Rack port of the Voltage Foundry Modular IRONMix (hardware V3).
//
// The hardware is two analog sections in 4HP:
//
//   Line-in mixer  two stereo inputs -> level pots -> L/R modular-level outputs
//   Output section L/R modular-level inputs -> level pot -> stereo headphone/line out
//
// In Rack the "outside world" those stereo jacks connect to is the audio
// interface, so the module doubles as an audio I/O module:
//
//   * Input 1 is normalled to audio-device inputs 1/2, Input 2 to inputs 3/4
//     (only while nothing is patched into that input's L jack — exactly as a
//     stereo cable plugged into the hardware jack would be).
//   * The headphone jack drives audio-device outputs 1/2, and is also a
//     2-channel polyphonic port so it can be recorded inside Rack.
//
// A 2-channel polyphonic cable plays the part of a stereo (TRS) cable
// throughout: into Input 1/2 L it carries L and R, the same as the hardware's
// stereo jack whose ring is normalled to the R jack's switch.
//
// The analog model follows the V3 schematic (PCB/IRONMix-PCB-V3.0):
//
//   input   C1 220n / (R5 100k || R1 1M) high-pass, ~8 Hz
//   U1      inverting, gain R15/R5 = 2.2 (line) or (R15||R11)/R5 = 0.216 (modular jumper)
//   POT1/2  50k linear, wiper loaded by the 22k summing resistor (R21..R24)
//   U3      inverting summer, gain R25/R21 = 4.55   -> MIX OUT L/R
//   U2      inverting, gain R19/R9 = 0.39
//   C11     10u into POT3 (~0.3 Hz high-pass)
//   POT3    50k linear, wiper loaded by R27 10k
//   U4/U5   inverting unity (R31/R27) + paralleled follower -> headphones
//
// Two inversions per path, so every path is non-inverting overall. Op-amps
// clip softly a little inside the +/-12 V rails (TL07x and NE5532 both swing to
// about 1.5 V from each rail; the rails are ~0.4 V low after the Schottky
// reverse-protection diodes).
//
// The audio-device bridge (DevicePort) is VCV Rack's own core Audio module
// port, src/core/Audio.cpp (Rack v2, GPL-3.0-or-later, (c) VCV), reused
// unchanged apart from naming. That is what lets IRONMix act as the engine's
// master clock source just like Rack's Audio module does.

#include "plugin.hpp"

#include "PanelLayout.hpp"

#include <cmath>

namespace ironmix {

// ── Level mapping between the analog world and the audio device ────────────
// 0 dBFS on the audio interface <-> 2 V peak at the jack (+5.2 dBu, a hot
// line level). With that, a +/-5 V modular signal through the output section
// at full level lands at -0.2 dBFS, and a full-scale device input in line mode
// reaches about +/-6.4 V at the mix outputs with its level pot at noon.
constexpr float kVoltsPerFullScale = 2.f;

// ── Component values (V3 schematic) ─────────────────────────────────────────
constexpr float kInGainLine = 220e3f / 100e3f;                           // R15/R5
constexpr float kInGainModular = (220e3f * 24e3f / (220e3f + 24e3f)) / 100e3f; // (R15||R11)/R5
constexpr float kMixGain = 100e3f / 22e3f;                               // R25/R21
constexpr float kOutSectionGain = 39e3f / 100e3f;                        // R19/R9
constexpr float kPotOhms = 50e3f;                                        // POT1..POT3
constexpr float kMixLoadOhms = 22e3f;                                    // R21..R24
constexpr float kHpLoadOhms = 10e3f;                                     // R27/R28
constexpr float kInputHpHz = 1.f / (2.f * float(M_PI) * (100e3f * 1e6f / (100e3f + 1e6f)) * 220e-9f);
constexpr float kOutputHpHz = 1.f / (2.f * float(M_PI) * kPotOhms * 10e-6f);

// Linear pot driven from a low impedance, wiper loaded by `load` to a virtual
// ground. Returns V(wiper)/V(top). The load is what bends the linear taper
// into something that feels close to audio taper.
inline float loadedPot(float a, float load) {
    a = clamp(a, 0.f, 1.f);
    if (a <= 0.f)
        return 0.f;
    float lower = a * kPotOhms;
    float par = lower * load / (lower + load);
    return par / ((1.f - a) * kPotOhms + par);
}

// Op-amp output stage: linear up to `knee`, then a tanh shoulder that
// flattens at `limit`. Continuous in value and slope at the knee.
inline float rail(float v, float knee = 9.5f, float limit = 10.5f) {
    float m = std::fabs(v);
    if (m <= knee)
        return v;
    float span = limit - knee;
    float s = knee + span * std::tanh((m - knee) / span);
    return v < 0.f ? -s : s;
}

// ── Audio device bridge (from VCV Rack src/core/Audio.cpp) ──────────────────
// TO_DEVICE: frames this module sends to the interface (headphones L/R).
// FROM_DEVICE: frames it receives (line in 1 L/R, line in 2 L/R).
template <int TO_DEVICE, int FROM_DEVICE>
struct DevicePort : audio::Port {
    Module *module;

    dsp::DoubleRingBuffer<dsp::Frame<TO_DEVICE>, 32768> engineInputBuffer;
    dsp::DoubleRingBuffer<dsp::Frame<FROM_DEVICE>, 32768> engineOutputBuffer;

    dsp::SampleRateConverter<TO_DEVICE> inputSrc;
    dsp::SampleRateConverter<FROM_DEVICE> outputSrc;

    // Port variable caches
    int deviceNumInputs = 0;
    int deviceNumOutputs = 0;
    float deviceSampleRate = 0.f;
    int requestedEngineFrames = 0;

    DevicePort(Module *module) {
        this->module = module;
        maxOutputs = TO_DEVICE;
        maxInputs = FROM_DEVICE;
        inputSrc.setQuality(6);
        outputSrc.setQuality(6);
    }

    void setMaster(bool master = true) {
        if (master) {
            APP->engine->setMasterModule(module);
        } else {
            // Unset master only if module is currently master
            if (isMaster())
                APP->engine->setMasterModule(NULL);
        }
    }

    bool isMaster() { return APP->engine->getMasterModule() == module; }

    void processInput(const float *input, int inputStride, int frames) override {
        deviceNumInputs = std::min(getNumInputs(), FROM_DEVICE);
        deviceNumOutputs = std::min(getNumOutputs(), TO_DEVICE);
        deviceSampleRate = getSampleRate();

        // Claim master module if there is none
        if (!APP->engine->getMasterModule()) {
            setMaster();
        }
        bool isMasterCached = isMaster();

        // Set sample rate of engine if engine sample rate is "auto".
        if (isMasterCached) {
            APP->engine->setSuggestedSampleRate(deviceSampleRate);
        }

        float engineSampleRate = APP->engine->getSampleRate();
        float sampleRateRatio = engineSampleRate / deviceSampleRate;

        // Consider engine buffers "too full" if they contain a bit more than the
        // audio device's number of frames, converted to engine sample rate.
        int maxEngineFrames = (int)std::ceil(frames * sampleRateRatio * 2.0) - 1;
        // If the engine output buffer is too full, clear it to keep latency low.
        // No need to clear if master because it's always cleared below.
        if (!isMasterCached && (int)engineOutputBuffer.size() > maxEngineFrames) {
            engineOutputBuffer.clear();
        }

        if (deviceNumInputs > 0) {
            // Always clear engine output if master
            if (isMasterCached) {
                engineOutputBuffer.clear();
            }
            // Set up sample rate converter
            outputSrc.setRates(deviceSampleRate, engineSampleRate);
            outputSrc.setChannels(deviceNumInputs);
            int inputFrames = frames;
            int outputFrames = engineOutputBuffer.capacity();
            outputSrc.process(input, inputStride, &inputFrames, (float *)engineOutputBuffer.endData(),
                              FROM_DEVICE, &outputFrames);
            engineOutputBuffer.endIncr(outputFrames);
            // Request exactly as many frames as we have in the engine output buffer.
            requestedEngineFrames = engineOutputBuffer.size();
        } else {
            // Upper bound on number of frames so that `audioOutputFrames >= frames`
            // when processOutput() is called.
            requestedEngineFrames =
                std::max((int)std::ceil(frames * sampleRateRatio) - (int)engineInputBuffer.size(), 0);
        }
    }

    void processBuffer(const float *input, int inputStride, float *output, int outputStride,
                       int frames) override {
        // Step engine
        if (isMaster() && requestedEngineFrames > 0) {
            APP->engine->stepBlock(requestedEngineFrames);
        }
    }

    void processOutput(float *output, int outputStride, int frames) override {
        float engineSampleRate = APP->engine->getSampleRate();
        float sampleRateRatio = engineSampleRate / deviceSampleRate;

        if (deviceNumOutputs > 0) {
            // Set up sample rate converter
            inputSrc.setRates(engineSampleRate, deviceSampleRate);
            inputSrc.setChannels(deviceNumOutputs);
            // Convert engine input -> audio output
            int inputFrames = engineInputBuffer.size();
            int outputFrames = frames;
            inputSrc.process((const float *)engineInputBuffer.startData(), TO_DEVICE, &inputFrames, output,
                             outputStride, &outputFrames);
            engineInputBuffer.startIncr(inputFrames);
            // Clamp output samples
            for (int i = 0; i < outputFrames; i++) {
                for (int j = 0; j < deviceNumOutputs; j++) {
                    float v = output[i * outputStride + j];
                    v = clamp(v, -1.f, 1.f);
                    output[i * outputStride + j] = v;
                }
            }
            // Fill the rest of the audio output buffer with zeros
            for (int i = outputFrames; i < frames; i++) {
                for (int j = 0; j < deviceNumOutputs; j++) {
                    output[i * outputStride + j] = 0.f;
                }
            }
        }

        // If the engine input buffer is too full, clear it to keep latency low.
        int maxEngineFrames = (int)std::ceil(frames * sampleRateRatio * 2.0) - 1;
        if ((int)engineInputBuffer.size() > maxEngineFrames) {
            engineInputBuffer.clear();
        }
    }

    void onStartStream() override {
        engineInputBuffer.clear();
        engineOutputBuffer.clear();
    }

    void onStopStream() override {
        deviceNumInputs = 0;
        deviceNumOutputs = 0;
        deviceSampleRate = 0.f;
        engineInputBuffer.clear();
        engineOutputBuffer.clear();
        // We can be in an Engine write-lock here (e.g. onReset() calls this
        // indirectly), so use non-locking master module API.
        if (APP->engine->getMasterModule() == module)
            APP->engine->setMasterModule_NoLock(NULL);
    }
};

} // namespace ironmix

using namespace ironmix;

struct IRONMix : Module {
    enum ParamId { IN1_LEVEL_PARAM, IN2_LEVEL_PARAM, OUT_LEVEL_PARAM, PARAMS_LEN };
    enum InputId { IN1_L_INPUT, IN1_R_INPUT, IN2_L_INPUT, IN2_R_INPUT, OUT_L_INPUT, OUT_R_INPUT, INPUTS_LEN };
    enum OutputId { MIX_L_OUTPUT, MIX_R_OUTPUT, HP_OUTPUT, OUTPUTS_LEN };
    enum LightId { LIGHTS_LEN };

    // J5 on the main board: where the output section's unpatched inputs come from.
    enum Normal { NORMAL_MIX, NORMAL_L_TO_R, NORMAL_NONE, NORMALS_LEN };

    static constexpr int TO_DEVICE = 2;   // headphones L/R
    static constexpr int FROM_DEVICE = 4; // line in 1 L/R, line in 2 L/R

    DevicePort<TO_DEVICE, FROM_DEVICE> port;

    // Jumper settings (persisted in the patch)
    int normal = NORMAL_MIX;
    bool modularLevel[2] = {false, false}; // J20 / J21 fitted

    // Coupling-capacitor high-passes: [input1 L,R, input2 L,R] and [out L,R]
    dsp::RCFilter inputHp[4];
    dsp::RCFilter outputHp[2];

    IRONMix() : port(this) {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configParam(IN1_LEVEL_PARAM, 0.f, 1.f, 0.5f, "Input 1 level", "%", 0.f, 100.f);
        configParam(IN2_LEVEL_PARAM, 0.f, 1.f, 0.5f, "Input 2 level", "%", 0.f, 100.f);
        configParam(OUT_LEVEL_PARAM, 0.f, 1.f, 0.5f, "Headphone / line out level", "%", 0.f, 100.f);

        configInput(IN1_L_INPUT, "Input 1 left / stereo (2-channel poly = stereo cable; "
                                 "unpatched = audio device in 1/2)");
        configInput(IN1_R_INPUT, "Input 1 right (overrides the stereo right channel)");
        configInput(IN2_L_INPUT, "Input 2 left / stereo (2-channel poly = stereo cable; "
                                 "unpatched = audio device in 3/4)");
        configInput(IN2_R_INPUT, "Input 2 right (overrides the stereo right channel)");
        configInput(OUT_L_INPUT, "Output section left");
        configInput(OUT_R_INPUT, "Output section right");
        configOutput(MIX_L_OUTPUT, "Mix left");
        configOutput(MIX_R_OUTPUT, "Mix right");
        configOutput(HP_OUTPUT, "Headphone / line out (stereo, 2-channel poly; also audio device out 1/2)");

        updateFilters();
        onReset();
    }

    ~IRONMix() {
        // Close the stream before DevicePort is destroyed, so the device thread
        // cannot call into a half-destructed module.
        port.setDriverId(-1);
    }

    void onReset() override {
        port.setDriverId(-1);
        normal = NORMAL_MIX;
        modularLevel[0] = modularLevel[1] = false;
    }

    void updateFilters() {
        float st = APP->engine->getSampleTime();
        for (auto &f : inputHp)
            f.setCutoffFreq(kInputHpHz * st);
        for (auto &f : outputHp)
            f.setCutoffFreq(kOutputHpHz * st);
    }

    void onSampleRateChange(const SampleRateChangeEvent &e) override {
        port.engineInputBuffer.clear();
        port.engineOutputBuffer.clear();
        updateFilters();
    }

    // A stereo input pair. The L jack takes a 2-channel cable as a stereo
    // plug; R, when patched, breaks the normal from the stereo plug's "ring".
    // Nothing in L: the audio device plays the part of the stereo plug.
    void readInputPair(int lId, int rId, const float *dev, float &l, float &r) {
        Input &inL = inputs[lId];
        Input &inR = inputs[rId];
        float ring;
        if (inL.isConnected()) {
            l = inL.getVoltage(0);
            // A mono plug shorts the ring to the sleeve: the right channel is
            // silent unless R is patched, same as the hardware.
            ring = inL.getChannels() >= 2 ? inL.getVoltage(1) : 0.f;
        } else {
            l = dev[0];
            ring = dev[1];
        }
        r = inR.isConnected() ? inR.getVoltageSum() : ring;
    }

    void process(const ProcessArgs &args) override {
        // ── Audio device -> line inputs ─────────────────────────────────────
        float dev[FROM_DEVICE] = {};
        if (!port.engineOutputBuffer.empty()) {
            dsp::Frame<FROM_DEVICE> f = port.engineOutputBuffer.shift();
            for (int i = 0; i < FROM_DEVICE; i++)
                dev[i] = f.samples[i] * kVoltsPerFullScale;
        }

        // ── Line-in mixer ───────────────────────────────────────────────────
        float in[4];
        readInputPair(IN1_L_INPUT, IN1_R_INPUT, &dev[0], in[0], in[1]);
        readInputPair(IN2_L_INPUT, IN2_R_INPUT, &dev[2], in[2], in[3]);

        float pot[2] = {params[IN1_LEVEL_PARAM].getValue(), params[IN2_LEVEL_PARAM].getValue()};
        float sum[2] = {0.f, 0.f}; // L, R
        for (int i = 0; i < 4; i++) {
            int ch = i / 2; // which input (1 or 2)
            inputHp[i].process(in[i]);
            float g = modularLevel[ch] ? kInGainModular : kInGainLine;
            float pre = rail(g * inputHp[i].highpass());
            sum[i & 1] += pre * loadedPot(pot[ch], kMixLoadOhms);
        }
        float mix[2] = {rail(kMixGain * sum[0]), rail(kMixGain * sum[1])};
        outputs[MIX_L_OUTPUT].setVoltage(mix[0]);
        outputs[MIX_R_OUTPUT].setVoltage(mix[1]);

        // ── Output section ──────────────────────────────────────────────────
        // J3/J4 switch contacts, as set by the J5 jumpers.
        Input &oL = inputs[OUT_L_INPUT];
        Input &oR = inputs[OUT_R_INPUT];
        float outL, outR;
        if (oL.isConnected())
            outL = oL.getChannels() >= 2 ? oL.getVoltage(0) : oL.getVoltageSum();
        else
            outL = (normal == NORMAL_MIX) ? mix[0] : 0.f;
        if (oR.isConnected())
            outR = oR.getVoltageSum();
        else if (oL.isConnected() && oL.getChannels() >= 2)
            outR = oL.getVoltage(1); // Rack-only: a 2-channel cable into L is stereo
        else if (normal == NORMAL_MIX)
            outR = mix[1];
        else if (normal == NORMAL_L_TO_R)
            outR = outL;
        else
            outR = 0.f;

        float level = loadedPot(params[OUT_LEVEL_PARAM].getValue(), kHpLoadOhms);
        float hp[2];
        float src[2] = {outL, outR};
        for (int c = 0; c < 2; c++) {
            float v = rail(kOutSectionGain * src[c]);
            outputHp[c].process(v);
            hp[c] = rail(outputHp[c].highpass() * level);
        }
        outputs[HP_OUTPUT].setChannels(2);
        outputs[HP_OUTPUT].setVoltage(hp[0], 0);
        outputs[HP_OUTPUT].setVoltage(hp[1], 1);

        // ── Headphones -> audio device ──────────────────────────────────────
        if (port.deviceNumOutputs > 0) {
            dsp::Frame<TO_DEVICE> f = {};
            f.samples[0] = hp[0] / kVoltsPerFullScale;
            f.samples[1] = hp[1] / kVoltsPerFullScale;
            if (!port.engineInputBuffer.full())
                port.engineInputBuffer.push(f);
        }
    }

    json_t *dataToJson() override {
        json_t *rootJ = json_object();
        json_object_set_new(rootJ, "audio", port.toJson());
        json_object_set_new(rootJ, "normal", json_integer(normal));
        json_object_set_new(rootJ, "in1Modular", json_boolean(modularLevel[0]));
        json_object_set_new(rootJ, "in2Modular", json_boolean(modularLevel[1]));
        return rootJ;
    }

    void dataFromJson(json_t *rootJ) override {
        if (json_t *j = json_object_get(rootJ, "audio"))
            port.fromJson(j);
        if (json_t *j = json_object_get(rootJ, "normal"))
            normal = clamp((int)json_integer_value(j), 0, NORMALS_LEN - 1);
        if (json_t *j = json_object_get(rootJ, "in1Modular"))
            modularLevel[0] = json_boolean_value(j);
        if (json_t *j = json_object_get(rootJ, "in2Modular"))
            modularLevel[1] = json_boolean_value(j);
    }
};

struct IRONMixWidget : ModuleWidget {
    IRONMixWidget(IRONMix *module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/IRONMix.svg")));

        auto mm = [](layout::Pos p) { return mm2px(Vec(p.x, p.y)); };

        addChild(createWidgetCentered<ScrewBlack>(mm(layout::SCREW_TOP)));
        addChild(createWidgetCentered<ScrewBlack>(mm(layout::SCREW_BOTTOM)));

        addParam(createParamCentered<BefacoTinyKnobBlack>(mm(layout::IN1_LEVEL), module, IRONMix::IN1_LEVEL_PARAM));
        addParam(createParamCentered<BefacoTinyKnobBlack>(mm(layout::IN2_LEVEL), module, IRONMix::IN2_LEVEL_PARAM));
        addParam(createParamCentered<BefacoTinyKnobRed>(mm(layout::OUT_LEVEL), module, IRONMix::OUT_LEVEL_PARAM));

        addInput(createInputCentered<PJ301MPort>(mm(layout::IN1_L), module, IRONMix::IN1_L_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm(layout::IN1_R), module, IRONMix::IN1_R_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm(layout::IN2_L), module, IRONMix::IN2_L_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm(layout::IN2_R), module, IRONMix::IN2_R_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm(layout::OUT_IN_L), module, IRONMix::OUT_L_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm(layout::OUT_IN_R), module, IRONMix::OUT_R_INPUT));

        addOutput(createOutputCentered<PJ301MPort>(mm(layout::MIX_OUT_L), module, IRONMix::MIX_L_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(mm(layout::MIX_OUT_R), module, IRONMix::MIX_R_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(mm(layout::HP_OUT), module, IRONMix::HP_OUTPUT));
    }

    void appendContextMenu(Menu *menu) override {
        IRONMix *module = getModule<IRONMix>();

        menu->addChild(new MenuSeparator);
        menu->addChild(createMenuLabel("Audio device (line in 1/2, 3/4 - headphones 1/2)"));
        appendAudioMenu(menu, &module->port);

        menu->addChild(new MenuSeparator);
        menu->addChild(createBoolMenuItem(
            "Master audio module", "", [=]() { return module->port.isMaster(); },
            [=](bool master) { module->port.setMaster(master); }));

        menu->addChild(new MenuSeparator);
        menu->addChild(createMenuLabel("Jumpers"));
        menu->addChild(createIndexPtrSubmenuItem(
            "Output normalization (J5)", {"Mix -> Out", "L -> R", "None"}, &module->normal));
        menu->addChild(createBoolPtrMenuItem("Input 1 modular level (J20)", "", &module->modularLevel[0]));
        menu->addChild(createBoolPtrMenuItem("Input 2 modular level (J21)", "", &module->modularLevel[1]));
    }
};

Model *modelIRONMix = createModel<IRONMix, IRONMixWidget>("IRONMix");
