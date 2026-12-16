# IRONMix — User Manual

<img src="./Images/IRONMix_Logo.png" alt="Logo" style="width:50%"/>

> ⚠️ **Hardware V3 is a new revision that hasn't been built and tested yet.** Wait for the first build report before ordering boards.

## What is it?

A modular rack is great at making sound, but it doesn't talk to the rest of your studio in the same way. Your phone, your desktop synth and your audio interface all work at _line level_, which is much quieter than the signals inside a Eurorack. Same happens for output as it's levels are much higher than line devices need.

IRONMix allows you to easily integrate your Eurorack with the rest of your studio, handling both incoming and outgoing audio signals and mixing them appropriately.

IRONMix is a 4HP adapter for both directions:

- **Getting sound in:** the top half (_Inputs_) mixes two stereo sources and brings them up to Eurorack level.
- **Getting sound out:** the bottom half (_Output_) takes your rack's stereo output down to headphone and line level, with a volume knob.

You can use either half on its own, or both together as a small standalone stereo mixer with a headphone output.

<img src="./Images/IRONMix_Panel_V3.png" alt="IRONMix front panel" style="width:20%"/>

## A tour of the panel

From top to bottom:

### Inputs 1 and 2

Each input has a **level knob** and two jacks, **∞/L** and **R**:

- **One stereo cable** (like the one from your phone's headphone jack): plug it into **∞/L**. The left and right channels both arrive through that one jack.
- **Two mono cables** (like two Eurorack modules): plug one into **∞/L** and one into **R**. Plugging into R takes over the right channel.
- **One mono cable into ∞/L only:** you'll hear it on the **left side only**. A mono plug grounds the right channel. To put a mono signal in the middle of the stereo image, send it to both ∞/L and R with a mult.

The level knob handles both kinds of signal, so there's no "line/Eurorack" switch:

- **Eurorack signals** (about 10 Vpp) come out at the same level with the knob at about **9 o'clock**. Above that they're boosted.
- **Synths, drum machines and audio interfaces** reach unity at around **1 or 2 o'clock**.
- **Phones** are the quietest source, so you'll use more of the knob. Turn the phone's own volume up first.

Gain stays clean until the knob. If something sounds distorted, turning the knob down always fixes it.

### Output (the gold jacks)

These are the **mix outputs**: everything from inputs 1 and 2 mixed together, as left and right at Eurorack level. Send them to a filter, an effect, a recorder, or straight into the output section below.

### Output section

- **L and R inputs:** patch the stereo signal you want to hear or send out of the rack. The dotted lines on the panel show what these jacks receive when nothing is patched; see the jumper section below.
- **Level knob:** the volume for the headphone/line output. **Turn it down before putting headphones on.**
- **Headphone jack (stereo):** plug in headphones, or a stereo cable to a mixer, recorder or audio interface. A full Eurorack signal (10 Vpp) at full level gives about 3.9 Vpp, a healthy line level, and plenty for most headphones.

## The jumper on the back

There's one 2×3 jumper block on the main board, labelled **Output Normalization**. It decides what the output section's L and R inputs receive when **nothing is patched into them**. Each side works independently: patching a cable into the output L input replaces only the left channel.

Fit the two jumper caps side by side, across the two rows next to the label you want:

- **Mix->Out** (top pair of rows): the mix from the top half feeds the output section. The module is then a complete stereo mixer: plug in two sources and listen on headphones, no patch cables needed. **This is the setting most people will want.**
- **L->R** (bottom pair of rows): a signal patched into the output's **L** input also plays on the right. Handy for listening to a mono voice in both ears. In this position nothing reaches the left input unless you patch it.
- **No jumpers:** the output section hears only what you patch into it.

The dotted lines on the panel show both options: the arcs from the gold mix outputs down to the L/R inputs are _Mix->Out_, and the short line between L and R is _L->R_.

## Patch ideas

- **Phone or laptop into the rack:** phone → ∞/L of Input 1. Gold outputs → your filter or effects. Bring the knob up until the level is right.
- **External synth through your Eurorack effects:** the synth's stereo out → Input 1, effects → output section → audio interface.
- **Four-channel mini mixer for modules:** four mono modules → the four input jacks. With _Mix->Out_, you hear the mix on headphones straight away.
- **Practice on headphones:** your rack's final stereo output → the output section L/R. Turn the level down, plug in headphones, then raise the level.
- **Mono voice in both ears:** set the jumpers to _L->R_ and patch the voice into the output section's L input.

## Specifications

- **Width:** 4HP
- **Depth:** about 30 mm
- **Power:** about 30 mA on +12 V and on −12 V at idle (estimated from the op-amp datasheets, not yet measured). Allow up to about 60 mA per rail when driving headphones loud. Protected against reverse connection with Schottky diodes.
- **Input impedance:** about 91 kΩ, which suits line and Eurorack sources. A passive guitar or bass needs about 1 MΩ, so put a DI box or a pedal in front of it.
- **Input gain:** unity before the knob, up to +16.7 dB with the knob fully up.
- **Input frequency response:** about 7 Hz to 48 kHz (−3 dB).
- **Mix outputs:** Eurorack level, 1 kΩ output resistance, up to about ±10 V before clipping.
- **Output section input impedance:** 100 kΩ.
- **Output section gain:** 0.39× (−8 dB) at full level. 10 Vpp in gives about 3.9 Vpp out.
- **Headphone driver:** two NE5532 op-amp halves in parallel per channel, about 11 Ω output impedance.

## Power

Use a standard 10-pin Eurorack power cable. The red stripe (−12 V) goes to the side marked **−12V** on the board. The module is protected if you plug it in backwards, but it won't work until you turn the cable round.

## Building it

IRONMix uses two boards stacked one behind the other, plus the panel:

- **The jacks board** sits right behind the panel and holds the jacks and knobs.
- **The main board** holds the surface-mount electronics and plugs into the back of the jacks board through three 2×5 headers.

The surface-mount parts are meant to come pre-assembled from the PCB fab (production files are in `PCB/IRONMix-PCB-V3.0/jlcpcb/`). You solder only the through-hole parts.

### Bill of materials (through-hole parts)

**Jacks board:**

- 3 × stereo 3.5 mm jack, Thonkiconn PJ366ST (green): Input 1 ∞/L, Input 2 ∞/L, headphones
- 6 × mono 3.5 mm jack, Thonkiconn PJ398SM (black): both R inputs, both mix outputs, output section L/R
- 3 × dual-gang 9 mm vertical potentiometer, Alps RK09L-style, **50 kΩ linear (B50K)**. Use linear: the circuit around the knobs already gives them a natural, log-like feel, and an audio-taper (A) pot would crowd most of the range into one end.
- 3 × 2×5 male pin header, 2.54 mm

**Main board:**

- 3 × 2×5 female pin socket, 2.54 mm
- 1 × 2×5 Eurorack power header, 2.54 mm (shrouded recommended)
- 1 × 2×3 male pin header, 2.54 mm, plus 2 jumper caps

**Panel hardware:** 3 knobs to fit the pots' D-shaft, 2 × M3 mounting screws.

### Assembly

1. **Main board:** solder the three 2×5 female sockets on the component (SMD) side. Solder the power header and the 2×3 jumper header on the other side, where the logos are.
2. **Jacks board:** solder the three 2×5 male headers on the **back** of the board.
3. Plug the two boards together to check that the headers line up. Then separate them again.
4. **Jacks board:** put the jacks and pots in place on the front, **but don't solder them yet**.
5. Fit the panel over the jacks and pots, and tighten all the jack nuts and pot nuts. This lines everything up with the panel holes.
6. Now solder the jacks and pots, then take the panel off again if you need access.
7. Plug the boards together, fit the jumper caps (start with _Mix->Out_), attach the knobs and you're done.

### First power-up

Before plugging in headphones:

1. Turn all three knobs fully down.
2. Power the rack and check that nothing gets warm.
3. Patch an oscillator into the output section, raise the level slowly, and listen through a speaker or a mixer first.
4. Then try the inputs: an oscillator into Input 1 ∞/L should appear on the gold L output, getting louder as you turn knob 1 up.

## VCV Rack

IRONMix is also a VCV Rack module, and in Rack it doubles as your **audio interface module**:

- Inputs 1 and 2 listen to your sound card's inputs 1/2 and 3/4 when nothing is patched into them.
- The headphone output plays through your sound card's outputs 1/2.
- A two-channel polyphonic cable acts as a stereo cable, just like plugging a stereo cable into the hardware's ∞/L jack.

Choose the sound card and set the jumper from the module's right-click menu. Details are in [vcv-plugin/README.md](vcv-plugin/README.md).

## Version history

- **v3.0:**
  - **Separate R jacks:** each input now takes one stereo cable or two mono cables.
  - **No input-level jumpers:** the inputs handle line and Eurorack levels without them, and never clip before the knob.
  - **New panel:** the FR4 panel is now generated from an SVG source.
  - **VCV Rack version.**
- **v1.0:** Initial release.

## License

The hardware design is licensed under the MIT License; see the [LICENSE](LICENSE) file.

---

Thank you for building IRONMix. Have fun connecting your rack to the rest of the world!
