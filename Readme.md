# IRONMix Eurorack Module

<img src="./Images/IRONMix_Logo.png" alt="Logo" style="width:50%"/>

Voltage Foundry Modular _IRONMix_ is the bridge between your Eurorack and everything outside it, in 4HP.

- **Top half — Inputs:** a stereo mixer for two outside sources: a phone, a synth, a drum machine, an audio interface. It also takes plain Eurorack signals, so you can use it as a small four-channel mixer.
- **Bottom half — Output:** takes a stereo signal from your rack, sets its level, and drives headphones or line-level gear (a mixer, a recorder or an audio interface).

The two halves work on their own or together. With nothing patched into the output section, the mix from the top half goes straight to your headphones.

<img src="./Images/IRONMix_Panel_V3.png" alt="IRONMix front panel" style="width:20%"/>

## Features

- **Two stereo inputs, each with a level knob.** Every input has a ∞/L jack and an R jack. Plug a stereo cable into ∞/L and you're done. Or use two mono cables, one in each jack, and mix two Eurorack modules instead.
- **Works with line level and Eurorack level, with no switches.** The inputs are unity-gain until the knob, and the knob adds up to +16.7 dB after it. Turning the knob down always fixes a hot signal.
- **Stereo mix outputs (L/R)** at Eurorack level.
- **Output section:** L/R inputs, a level knob and a stereo headphone/line output with a paralleled NE5532 driver per channel.
- **Output normalization jumper on the back:** _Mix → Out_ (the mix plays through the headphone output when nothing is patched), _L → R_ (a mono signal plays in both ears), or off.
- **VCV Rack version** that also works as an audio interface module (see below).

Check the module on [ModularGrid](https://modulargrid.net/e/other-unknown-ironmix-by-voltage-foundry-modular).

## Manual

Everything about using it, the back-panel jumper, specifications and building it is in the [Manual](Manual.md).

## VCV Rack

IRONMix is also a VCV Rack module. In Rack it doubles as your audio interface module: the stereo inputs listen to your sound card's inputs when nothing is patched into them, and the headphone output plays through its outputs. See [vcv-plugin/README.md](vcv-plugin/README.md).

## Repository layout

- `PCB/IRONMix-PCB-V3.0/`: current KiCad project, with the schematic, both boards (main and jacks) and production files.
- `PCB/IRONMix-PCB-V1.0/`, `PCB/IRONMix-PCB-V2.0/`: earlier hardware revisions, kept for reference.
- `Panel/IRONMix-Panel.svg`: front panel source. Gingerbread converts it to KiCad/Gerbers, and `make vcv-panel` builds the VCV panel from it.
- `vcv-plugin/`: the VCV Rack plugin.
- `tools/`: `make_vcv_panel.py`, which builds the Rack panel and widget positions from the panel SVG.

## Contact

For support and inquiries, please open an issue on the [GitHub repository](https://github.com/VoltageFoundryMod/IRONMix).

## License

The hardware design (schematics, PCBs and panel) is licensed under the MIT License; see [LICENSE](LICENSE). The VCV Rack plugin is GPL-3.0-or-later, because it reuses VCV Rack's own audio interface code; see [vcv-plugin/LICENSE.txt](vcv-plugin/LICENSE.txt).
