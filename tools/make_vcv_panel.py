#!/usr/bin/env python3
"""Build the VCV Rack panel and widget layout from the hardware panel SVG.

    python tools/make_vcv_panel.py [--no-inkscape]

Reads   Panel/IRONMix-Panel.svg          (the Gingerbread source, single truth)
Writes  vcv-plugin/res/IRONMix.svg        (what Rack draws)
        vcv-plugin/src/PanelLayout.hpp    (widget positions, in mm)

The hardware panel and the Rack panel must agree on where every jack and pot
sits, so the positions are not transcribed by hand: they are read from the
circles on the `Drill` layer, which are the very holes the FR4 panel is drilled
with. Each circle is named (`inkscape:label`) after the control it holds.

What changes between the two:

* Width. The FR4 panel is 19.96 mm (a hair under 4HP so it fits beside its
  neighbours); Rack wants exactly 4HP = 20.32 mm. The artwork is centred on a
  20.32 mm canvas, i.e. shifted right by 0.18 mm, and the widget positions with
  it.
* The `Drill` layer is dropped: Rack draws its own jacks and knobs there.
* Hidden layers (`display:none`) are dropped.
* Text becomes paths and dashed strokes become filled outlines. Rack's SVG
  renderer (nanosvg + NanoVG) draws neither <text> nor stroke dashes, so the
  dotted normalisation arrows would come out as solid lines and the labels
  would vanish. Both conversions are done by Inkscape, run under its own
  application id so it never attaches to an Inkscape window you have open.
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Panel", "IRONMix-Panel.svg")
OUT_SVG = os.path.join(ROOT, "vcv-plugin", "res", "IRONMix.svg")
OUT_HPP = os.path.join(ROOT, "vcv-plugin", "src", "PanelLayout.hpp")

SVG = "http://www.w3.org/2000/svg"
INK = "http://www.inkscape.org/namespaces/inkscape"
SODI = "http://sodipodi.sourceforge.net/DTD/sodipodi-0.dtd"
ET.register_namespace("", SVG)
ET.register_namespace("inkscape", INK)
ET.register_namespace("sodipodi", SODI)
ET.register_namespace("svg", SVG)
LABEL = f"{{{INK}}}label"

RACK_WIDTH_MM = 20.32  # 4HP
BG_COLOR = "#262b33"   # the panel colour the Edge.Cuts layer is filled with

# Drill-layer label -> C++ constant name, in the order they appear on the panel.
CONTROLS = [
    ("Input1_Vol", "IN1_LEVEL"),
    ("Input1_L", "IN1_L"),
    ("Input1_R", "IN1_R"),
    ("Input2_L", "IN2_L"),
    ("Input2_R", "IN2_R"),
    ("Input2_Vol", "IN2_LEVEL"),
    ("Out_L", "MIX_OUT_L"),
    ("Out_R", "MIX_OUT_R"),
    ("Out_In_L", "OUT_IN_L"),
    ("Out_In_R", "OUT_IN_R"),
    ("Output_Vol", "OUT_LEVEL"),
    ("HP_Out", "HP_OUT"),
]


# msys2 / Cygwin Python (what `python` is inside the root Makefile on Windows,
# which puts msys2 first on PATH) only speaks POSIX paths, while Inkscape is a
# native Windows program that only reads Windows paths.
POSIX_ON_WINDOWS = sys.platform in ("msys", "cygwin")


def native_path(p):
    """Path as Inkscape (a native program) must be given it."""
    if POSIX_ON_WINDOWS:
        return subprocess.run(["cygpath", "-w", p], check=True, capture_output=True,
                              text=True).stdout.strip()
    return p


def find_inkscape():
    candidates = [shutil.which("inkscape"), shutil.which("inkscape.exe")]
    if POSIX_ON_WINDOWS:
        candidates.append("/c/Program Files/Inkscape/bin/inkscape.exe")
    elif os.name == "nt":
        candidates.append(r"C:\Program Files\Inkscape\bin\inkscape.exe")
    else:
        candidates.append("/Applications/Inkscape.app/Contents/MacOS/inkscape")
    for c in candidates:
        if c and os.path.exists(c):
            return c
    return None


def visibly_dashed(style):
    """True if `style` draws a dashed stroke (not just carries a stale dasharray)."""
    s = dict(kv.split(":", 1) for kv in (style or "").split(";") if ":" in kv)
    s = {k.strip(): v.strip() for k, v in s.items()}
    if not re.match(r"\d", s.get("stroke-dasharray", "")):
        return False
    if s.get("stroke", "none") == "none":
        return False
    try:
        if float(re.match(r"[\d.]+", s.get("stroke-width", "1")).group(0)) == 0:
            return False
        if float(s.get("stroke-opacity", "1")) == 0:
            return False
    except (AttributeError, ValueError):
        pass
    return True


def unit_scale(root):
    """mm per user unit, from width="..mm" and the viewBox."""
    w = float(re.match(r"([\d.]+)mm", root.get("width")).group(1))
    vb = [float(v) for v in root.get("viewBox").split()]
    return w / vb[2], vb


def main(argv):
    use_inkscape = "--no-inkscape" not in argv
    tree = ET.parse(SRC)
    root = tree.getroot()
    mm, vb = unit_scale(root)
    width_mm = vb[2] * mm
    x_off_mm = (RACK_WIDTH_MM - width_mm) / 2.0

    # ── Positions from the Drill layer ─────────────────────────────────────
    drill = next(g for g in root if g.get("id") == "Drill")
    if drill.get("transform"):
        raise SystemExit("Drill layer has a transform; flatten it in Inkscape first")
    holes = {}
    strays = []
    for c in list(drill):
        tag = c.tag.split("}")[1]
        if tag != "circle":
            # Gingerbread turns only circles on this layer into holes, so this
            # shape will not appear on the FR4 panel. Keep it on the Rack panel
            # (as artwork) and say so, rather than silently dropping it too.
            print(f"WARNING: Drill layer holds a <{tag}> ({c.get('id')}); it will "
                  "not reach the FR4 panel - move it to F.SilkS.", file=sys.stderr)
            drill.remove(c)
            strays.append(c)
            continue
        if c.get("transform"):
            raise SystemExit(f"drill circle {c.get(LABEL)} has a transform")
        if c.get(LABEL) in holes:
            raise SystemExit(f"two drill circles are labelled {c.get(LABEL)}")
        holes[c.get(LABEL)] = (
            float(c.get("cx")) * mm + x_off_mm,
            float(c.get("cy")) * mm,
            float(c.get("r")) * mm * 2.0,
        )
    missing = [lbl for lbl, _ in CONTROLS if lbl not in holes]
    if missing:
        raise SystemExit(f"Drill layer is missing: {', '.join(missing)}")

    # ── Rack panel artwork ─────────────────────────────────────────────────
    if strays:
        for c in list(drill):
            drill.remove(c)  # the hole circles; Rack draws its own jacks/knobs
        drill.extend(strays)
        drill.set(LABEL, "DrillStrays")
        drill.set("id", "DrillStrays")
    else:
        root.remove(drill)
    for el in list(root):
        tag = el.tag.split("}")[1]
        if tag == "namedview":
            root.remove(el)
        elif "display:none" in (el.get("style") or ""):
            root.remove(el)
        elif tag == "g":
            for sub in list(el):
                if "display:none" in (sub.get("style") or ""):
                    el.remove(sub)
    layers = [el for el in list(root) if el.tag == f"{{{SVG}}}g"]
    shift = round(x_off_mm / mm, 4)
    wrap = ET.Element(f"{{{SVG}}}g", {"id": "rack-centre",
                                       "transform": f"translate({shift},0)"})
    for el in layers:
        root.remove(el)
        wrap.append(el)
    bg = ET.Element(f"{{{SVG}}}rect", {
        "id": "rack-background", "x": "0", "y": "0",
        "width": f"{RACK_WIDTH_MM / mm:g}", "height": f"{vb[3]:g}",
        "style": f"fill:{BG_COLOR};stroke:none"})
    root.append(bg)
    root.append(wrap)
    root.set("width", f"{RACK_WIDTH_MM}mm")
    root.set("viewBox", f"0 0 {RACK_WIDTH_MM / mm:g} {vb[3]:g}")

    dashed = [el.get("id") for el in root.iter()
              if visibly_dashed(el.get("style")) and el.get("id")]

    os.makedirs(os.path.dirname(OUT_SVG), exist_ok=True)
    tmpdir = tempfile.mkdtemp(prefix="ironmix-panel-")
    tmp = os.path.join(tmpdir, "IRONMix.svg")
    tree.write(tmp, encoding="utf-8", xml_declaration=True)

    if use_inkscape:
        ink = find_inkscape()
        if not ink:
            raise SystemExit("Inkscape not found (needed to turn text into paths). "
                             "Install it or pass --no-inkscape for a preview.")
        actions = []
        if dashed:
            actions.append("select-by-id:" + ",".join(dashed))
            actions.append("object-stroke-to-path")
            actions.append("select-clear")
        actions += ["select-by-element:text", "object-to-path",
                    "export-plain-svg", f"export-filename:{native_path(OUT_SVG)}", "export-do"]
        subprocess.run([ink, "--app-id-tag=ironmixpanel", "--batch-process", native_path(tmp),
                        "--actions=" + "; ".join(actions)],
                       check=True, stdin=subprocess.DEVNULL,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                       timeout=600)
        out_root = ET.parse(OUT_SVG).getroot()
        if any("".join(t.itertext()).strip() for t in out_root.iter(f"{{{SVG}}}text")):
            raise SystemExit("text survived the conversion - is the panel font installed?")
        if any(visibly_dashed(el.get("style")) for el in out_root.iter()):
            raise SystemExit("a dashed stroke survived the conversion")
    else:
        shutil.copy(tmp, OUT_SVG)
    shutil.rmtree(tmpdir, ignore_errors=True)

    # ── Widget layout header ───────────────────────────────────────────────
    lines = [
        "// GENERATED by tools/make_vcv_panel.py from Panel/IRONMix-Panel.svg - do not edit.",
        "// Centres of the panel holes in mm from the Rack panel's top-left corner",
        f"// (hardware panel {width_mm:.2f} mm wide, centred on 4HP = {RACK_WIDTH_MM} mm).",
        "#pragma once",
        "",
        "namespace ironmix {",
        "namespace layout {",
        "",
        "struct Pos {",
        "    float x, y;",
        "};",
        "",
    ]
    for lbl, name in CONTROLS:
        x, y, d = holes[lbl]
        lines.append(f"constexpr Pos {name} = {{{x:.3f}f, {y:.3f}f}}; // {lbl}, hole {d:.1f} mm")
    # Mounting slots: centre of the Edge.Cuts slots, 7.5 mm from the left edge
    # of the hardware panel, 3 mm from top and bottom (Eurorack standard).
    lines += [
        "",
        f"constexpr Pos SCREW_TOP = {{{7.5 + x_off_mm:.3f}f, 3.000f}};",
        f"constexpr Pos SCREW_BOTTOM = {{{7.5 + x_off_mm:.3f}f, 125.500f}};",
        "",
        "} // namespace layout",
        "} // namespace ironmix",
        "",
    ]
    os.makedirs(os.path.dirname(OUT_HPP), exist_ok=True)
    with open(OUT_HPP, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))

    size = os.path.getsize(OUT_SVG)
    print(f"panel:  {os.path.relpath(OUT_SVG, ROOT)}  ({size / 1e6:.2f} MB)")
    print(f"layout: {os.path.relpath(OUT_HPP, ROOT)}  ({len(CONTROLS)} controls, "
          f"x offset {x_off_mm:+.3f} mm)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
