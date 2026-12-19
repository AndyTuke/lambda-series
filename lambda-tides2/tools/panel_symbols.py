#!/usr/bin/env python3
"""Reads the printed shapes of an upstream panel drawing (tides2.ai, a PDF 1.5 file; the panel
art is CC-BY-SA 3.0, see lambda-tides2/symbols/README.md) and cuts out the panel symbols.

Only the "impression" (print) layer is read. Each painted shape becomes an SVG path in panel
millimetres, y down, top-left origin.

    python panel_symbols.py <tides2.ai> --preview <out.png>   every shape, numbered, for checking
    python panel_symbols.py <tides2.ai> --write <folder>      the symbol files (SYMBOLS below)
"""
from __future__ import annotations

import json
import re
import sys
import zlib
from pathlib import Path

PT_TO_MM = 25.4 / 72.0
TOKEN = re.compile(rb"/[^\s/\[\]()<>]+|\[|\]|\([^)]*\)|[-+]?(?:\d+\.?\d*|\.\d+)|[A-Za-z*'\"]+")


def page_content(data: bytes) -> tuple[bytes, float]:
    """The decompressed page content stream holding the layers, and the page height (pt)."""
    height = float(re.search(rb"/MediaBox\[\s*[\d.]+\s+[\d.]+\s+[\d.]+\s+([\d.]+)", data).group(1))
    for match in re.finditer(rb"(\d+) 0 obj\s*<<(.*?)>>\s*stream\r?\n", data, re.S):
        if b"FlateDecode" not in match.group(2) or b"ASCII85" in match.group(2):
            continue
        end = data.find(b"endstream", match.end())
        try:
            body = zlib.decompress(data[match.end():end])
        except zlib.error:
            continue
        if b"BDC" in body:
            return body, height
    raise ValueError("no layered page content found")


def layer_names(data: bytes) -> dict[str, str]:
    """Marked-content tag (MC0...) -> layer name."""
    props = re.search(rb"/Properties<<(.*?)>>", data, re.S).group(1)
    names = {}
    for tag, ref in re.findall(rb"/(MC\d+) (\d+) 0 R", props):
        obj = re.search(rb"\b" + ref + rb" 0 obj\s*<<(.*?)>>", data, re.S).group(1)
        names[tag.decode()] = re.search(rb"/Name\(([^)]*)\)", obj).group(1).decode()
    return names


def shapes(path: Path, layer: str = "impression") -> list[dict]:
    """Painted shapes of one layer: {"d": SVG path in mm, "fill" or "stroke", "colour",
    "width" (mm, strokes), "rule" ("evenodd" or "nonzero"), "box": [x0, y0, x1, y1] mm}."""
    data = path.read_bytes()
    content, height = page_content(data)
    names = layer_names(data)
    ctm, stack, operands = [1.0, 0.0, 0.0, 1.0, 0.0, 0.0], [], []
    fill, stroke, width = (0, 0, 0, 1), (0, 0, 0, 1), 1.0
    layers, current, out = [], [], []

    def point(x, y):
        a, b, c, d, e, f = ctm
        px, py = a * x + c * y + e, b * x + d * y + f
        return px * PT_TO_MM, (height - py) * PT_TO_MM

    def paint(kind, rule):
        if not current or not layers or layers[-1] != layer:
            return
        d, xs, ys = [], [], []
        for op, pts in current:
            d.append(op + " " + " ".join(f"{x:.3f} {y:.3f}" for x, y in pts) if pts else op)
            xs += [x for x, _ in pts]
            ys += [y for _, y in pts]
        if xs:
            scale = (abs(ctm[0] * ctm[3] - ctm[1] * ctm[2])) ** 0.5
            out.append({"d": " ".join(d), "ops": list(current), "kind": kind, "rule": rule,
                        "colour": fill if kind == "fill" else stroke,
                        "width": width * scale * PT_TO_MM,
                        "box": [min(xs), min(ys), max(xs), max(ys)]})

    for raw in TOKEN.findall(content):
        token = raw.decode("latin-1")
        if re.fullmatch(r"[-+]?(?:\d+\.?\d*|\.\d+)", token) or token[0] in "/[]( ":
            operands.append(token)
            continue
        nums = [float(o) for o in operands if re.fullmatch(r"[-+]?(?:\d+\.?\d*|\.\d+)", o)]
        if token == "BDC":
            layers.append(names.get(operands[-1].lstrip("/"), operands[-1]))
        elif token == "BMC":
            layers.append(layers[-1] if layers else "")
        elif token == "EMC":
            layers.pop()
        elif token == "q":
            stack.append((ctm[:], fill, stroke, width))
        elif token == "Q":
            ctm, fill, stroke, width = stack.pop()
        elif token == "cm":
            a, b, c, d, e, f = nums[-6:]
            A, B, C, D, E, F = ctm
            ctm = [a * A + b * C, a * B + b * D, c * A + d * C, c * B + d * D, e * A + f * C + E, e * B + f * D + F]
        elif token == "k":
            fill = tuple(nums[-4:])
        elif token == "K":
            stroke = tuple(nums[-4:])
        elif token == "g":
            fill = (0, 0, 0, 1 - nums[-1])
        elif token == "G":
            stroke = (0, 0, 0, 1 - nums[-1])
        elif token == "w":
            width = nums[-1]
        elif token == "m":
            current.append(("M", [point(*nums[-2:])]))
        elif token == "l":
            current.append(("L", [point(*nums[-2:])]))
        elif token == "c":
            n = nums[-6:]
            current.append(("C", [point(n[0], n[1]), point(n[2], n[3]), point(n[4], n[5])]))
        elif token in ("v", "y"):
            n = nums[-4:]
            last = current[-1][1][-1] if current else point(n[0], n[1])
            if token == "v":
                current.append(("C", [last, point(n[0], n[1]), point(n[2], n[3])]))
            else:
                current.append(("C", [point(n[0], n[1]), point(n[2], n[3]), point(n[2], n[3])]))
        elif token == "h":
            current.append(("Z", []))
        elif token == "re":
            x, y, w, h = nums[-4:]
            current += [("M", [point(x, y)]), ("L", [point(x + w, y)]), ("L", [point(x + w, y + h)]),
                        ("L", [point(x, y + h)]), ("Z", [])]
        elif token in ("f", "F", "f*", "B", "B*", "b", "b*", "S", "s", "n"):
            if token in ("s", "b", "b*"):
                current.append(("Z", []))
            if token in ("f", "F", "f*", "B", "B*", "b", "b*"):
                paint("fill", "evenodd" if "*" in token else "nonzero")
            if token in ("S", "s", "B", "B*", "b", "b*"):
                paint("stroke", "nonzero")
            current = []
        operands = []
    return out


def css(colour) -> str:
    """CMYK (0..1) -> #rrggbb."""
    c, m, y, k = colour
    return "#%02x%02x%02x" % tuple(round(255 * (1 - v) * (1 - k)) for v in (c, m, y))


def inside(box, area, slack=0.05) -> bool:
    return (box[0] >= area[0] - slack and box[1] >= area[1] - slack and
            box[2] <= area[0] + area[2] + slack and box[3] <= area[1] + area[3] + slack)


def preview(items: list[dict], target: Path, scale: float = 12.0) -> None:
    import skia
    w, h = 70.8, 128.5
    surface = skia.Surface(int(w * scale), int(h * scale))
    canvas = surface.getCanvas()
    canvas.clear(skia.ColorWHITE)
    canvas.scale(scale, scale)
    font = skia.Font(skia.Typeface("Arial"), 0.9)
    for i, item in enumerate(items):
        p = skia.Path()
        for op, pts in item["ops"]:
            if op == "M":
                p.moveTo(*pts[0])
            elif op == "L":
                p.lineTo(*pts[0])
            elif op == "C":
                p.cubicTo(*pts[0], *pts[1], *pts[2])
            else:
                p.close()
        if item["rule"] == "evenodd":
            p.setFillType(skia.PathFillType.kEvenOdd)
        paint = skia.Paint(AntiAlias=True, Color=skia.Color(*[int(x[1:][j:j + 2], 16) for x in [css(item["colour"])] for j in (0, 2, 4)]))
        if item["kind"] == "stroke":
            paint.setStyle(skia.Paint.kStroke_Style)
            paint.setStrokeWidth(max(item["width"], 0.05))
        canvas.drawPath(p, paint)
    for i, item in enumerate(items):
        b = item["box"]
        canvas.drawString(str(i), b[2], b[1] + 0.8, font, skia.Paint(Color=skia.ColorRED, AntiAlias=True))
    surface.makeImageSnapshot().save(str(target), skia.kPNG)


def svg(items: list[dict], area, colour: str | None = None) -> str:
    """One symbol: the shapes inside `area` (x, y, w, h mm), in a viewBox of the area in mm."""
    x, y, w, h = area
    paths = []
    for item in items:
        if not inside(item["box"], area):
            continue
        d = re.sub(r"(-?\d+\.\d+) (-?\d+\.\d+)",
                   lambda m: f"{float(m.group(1)) - x:.3f} {float(m.group(2)) - y:.3f}", item["d"])
        if item["kind"] == "fill":
            paths.append(f'<path d="{d}" fill="{colour or css(item["colour"])}" fill-rule="{item["rule"]}"/>')
        else:
            paths.append(f'<path d="{d}" fill="none" stroke="{colour or css(item["colour"])}" '
                         f'stroke-width="{item["width"]:.3f}"/>')
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w:.3f} {h:.3f}">{"".join(paths)}</svg>'


# Symbol file stem -> index of its shape in shapes() (checked against the --preview picture).
# Mode discs carry the hardware's colour code: green, amber, magenta for the 1st, 2nd and 3rd
# setting (the knocked-out pictogram shows the plate through). The scale marks are numbered in
# the knob's direction of travel, from its left stop to its right stop.
SYMBOLS = {
    "range-low": 206, "range-medium": 207,
    "ramp-ad": 201, "ramp-looping": 202, "ramp-ar": 203,
    "output-amplitude": 213, "output-slope-phase": 214, "output-frequency": 212,
    "shape-1": 156, "shape-2": 158, "shape-3": 160, "shape-4": 155, "shape-5": 161, "shape-6": 159, "shape-7": 157,
    "slope-1": 163, "slope-2": 162, "slope-3": 164,
    "smoothness-1": 167, "smoothness-2": 165, "smoothness-3": 166,
}


def write(items: list[dict], folder: Path) -> dict:
    """One SVG per symbol (viewBox in mm, the shape's own box plus 0.1 mm), and symbols.json with
    each symbol's box on the panel (mm) and colour, for the layout."""
    folder.mkdir(parents=True, exist_ok=True)
    index = {}
    for stem, i in SYMBOLS.items():
        x0, y0, x1, y1 = items[i]["box"]
        area = (x0 - 0.1, y0 - 0.1, x1 - x0 + 0.2, y1 - y0 + 0.2)
        (folder / f"{stem}.svg").write_text(svg(items, area) + "\n", encoding="utf-8", newline="\n")
        index[stem] = {"box_mm": [round(v, 3) for v in area], "colour": css(items[i]["colour"])}
    (folder / "symbols.json").write_text(json.dumps(index, indent=1) + "\n", encoding="utf-8", newline="\n")
    return index


if __name__ == "__main__":
    source = Path(sys.argv[1])
    found = shapes(source)
    if sys.argv[2] == "--preview":
        preview(found, Path(sys.argv[3]))
        Path(sys.argv[3]).with_suffix(".json").write_text(json.dumps(
            [{"i": i, "kind": s["kind"], "colour": css(s["colour"]), "box": [round(v, 2) for v in s["box"]]}
             for i, s in enumerate(found)], indent=0))
        print(f"{len(found)} shapes")
    elif sys.argv[2] == "--write":
        print(f"wrote {len(write(found, Path(sys.argv[3])))} symbols to {sys.argv[3]}")
