#pragma once
#include <rack.hpp>

using namespace rack;

extern Plugin *pluginInstance;

extern Model *modelIRONMix;

// Befaco tiny knob colour variants, as defined in VCVRack/Befaco
// (src/plugin.hpp, GPL-3.0-or-later). BefacoTinyKnob itself (white body,
// black pointer) ships with Rack; these swap its artwork for the copies in
// res/components/, which are (c) VCV, CC BY-NC 4.0 - see LICENSE.txt.
struct BefacoTinyKnobRed : BefacoTinyKnob {
    BefacoTinyKnobRed() {
        setSvg(Svg::load(asset::plugin(pluginInstance, "res/components/BefacoTinyPointWhite.svg")));
        bg->setSvg(Svg::load(asset::plugin(pluginInstance, "res/components/BefacoTinyKnobRed_bg.svg")));
    }
};

struct BefacoTinyKnobBlack : BefacoTinyKnob {
    BefacoTinyKnobBlack() {
        setSvg(Svg::load(asset::plugin(pluginInstance, "res/components/BefacoTinyPointWhite.svg")));
        bg->setSvg(Svg::load(asset::plugin(pluginInstance, "res/components/BefacoTinyKnobBlack_bg.svg")));
    }
};
