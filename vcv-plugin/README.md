# IRONMix — VCV Rack plugin

The IRONMix hardware, modelled from the V3 schematic, and doubling as an
audio-interface I/O module.

## What it does in Rack

| Panel                  | In Rack                                                                                                                                                       |
| ---------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Input 1 / Input 2 ∞/L  | Input L. A **2-channel poly cable acts as a stereo (TRS) cable**: channel 1 = L, channel 2 = R. **Unpatched: the audio device's inputs 1/2 (Input 1) or 3/4 (Input 2).** |
| Input 1 / Input 2 R    | Overrides the right channel, like the hardware's R jack breaking the normal from the stereo jack's ring. A mono cable in L with nothing in R gives silence on R, as on the hardware. |
| 1 / 2 knobs            | Input levels (50k linear pot loaded by the 22k summing resistor, as on the PCB), up to +16.7 dB                                                               |
| Output (gold) jacks    | Mix L / R, modular level                                                                                                                                      |
| L / R (lower box)      | Output-section inputs                                                                                                                                         |
| Level                  | Headphone / line level                                                                                                                                        |
| Headphone jack         | **Audio device outputs 1/2**, and also a 2-channel poly output carrying the line-level signal for recording inside Rack                                     |

The context menu has the audio driver/device selection (same menu as Rack's
own Audio module), *Master audio module*, and the back-panel jumper:

- **Output normalization (J5)**: *Mix → Out* (default), *L → R*, *None*

The inputs take line and eurorack levels without a jumper: unity before the
pot, up to +16.7 dB after it. A 10 Vpp eurorack signal reaches unity at about
9 o'clock; a phone or synth line out reaches 10 Vpp well before full.

Level mapping: 0 dBFS on the interface = 2 V peak at the jack. A ±5 V signal
through the output section at full level reaches −0.2 dBFS.

Only one module drives the engine clock: if IRONMix is the first audio module
to open a device it becomes the master, like Rack's Audio module.

## Building

From the repository root:

```sh
make vcv            # build
make vcv-install    # build + install into Rack's user plugin folder
make vcv-dist       # package the .vcvplugin
make vcv-panel      # regenerate res/IRONMix.svg + src/PanelLayout.hpp from Panel/IRONMix-Panel.svg
```

Needs the Rack SDK (`RACK_DIR`, or `../../Rack-SDK` from the repo), and on
Windows msys2 at `C:/msys64` (override with `MSYS=`). `make vcv-panel` needs
Inkscape and the panel font (Ioskeley Mono) installed.

The panel and widget positions are generated, never edited by hand: widget
positions come from the named circles on the panel SVG's `Drill` layer, the
same holes the FR4 panel is drilled with.

## CI and releases

[.github/workflows/vcv-plugin.yml](../.github/workflows/vcv-plugin.yml) builds
the plugin for Windows, Linux and macOS (x64 and arm64) on every push or pull
request that touches the plugin. To publish a release, set `version` in
`plugin.json`, commit, then push a matching tag:

```sh
git tag -a v2.0.1 -m "IRONMix VCV 2.0.1" && git push origin v2.0.1
```

The workflow checks that the tag matches `plugin.json` and attaches all four
`.vcvplugin` packages to a GitHub release. A tag with a suffix (`v2.1.0-rc1`)
is published as a pre-release. CI builds the committed panel, so run
`make vcv-panel` and commit before tagging if the panel changed.

## License

GPL-3.0-or-later: the audio-device bridge is VCV Rack's own `core/Audio.cpp`
port code. See [LICENSE.txt](LICENSE.txt). The hardware stays MIT.
