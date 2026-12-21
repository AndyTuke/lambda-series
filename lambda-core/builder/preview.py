"""Offline picture of a panel.Window, to check a layout and its drawings before loading it in
Bitwig. It reproduces what was measured live: SVG images drawn at their viewBox size in px,
centred in their rect (never scaled); SkSL drawings stretched over their rect with iResolution in
px; later items on top; panel expressions on is_visible. Bitwig's own controls (knobs, popups,
text fields) are drawn as labelled outlines, because their look is Bitwig's.

    preview.render(window, "out.png", values={"RAMP_MODE": 1}, inputs={4: (...), 5: (...)},
                   names={id(atom): "Looping"})
"""
from __future__ import annotations

import re

import skia

from layout import KNOB_UNITS, PX

SCALE = 2   # output px per SVG px


def _visible(entry: dict, values: dict) -> bool:
    condition = entry.get("condition")
    if not condition:
        return True
    # Bitwig's test language as far as probed (> < == && || * brackets): evaluated as Python.
    expression = condition.replace("&&", " and ").replace("||", " or ")
    return bool(eval(expression, {"__builtins__": {}}, {k: float(x) for k, x in values.items()}))


def render(window, target: str, values: dict, inputs: dict, labels: dict | None = None) -> None:
    """values: preset id -> choice value (for expressions). inputs: core output index -> the
    four floats it sends. labels: id(atom) -> the text a Bitwig control would show."""
    labels = labels or {}
    k = PX * SCALE
    surface = skia.Surface(window.width * k, window.height * k)
    canvas = surface.getCanvas()
    canvas.clear(skia.ColorBLACK)
    font = skia.Font(skia.Typeface("Arial"), 5.5 * SCALE)
    outline = skia.Paint(Color=skia.Color(120, 160, 255), Style=skia.Paint.kStroke_Style, StrokeWidth=1, AntiAlias=True)
    ink = skia.Paint(Color=skia.Color(150, 180, 255), AntiAlias=True)
    for entry in window.record:
        x, y, w, h = entry["rect"]
        rx, ry, rw, rh = x * k, y * k, w * k, h * k
        cid = entry["cid"]
        if cid == 5517:
            code = "uniform float3 iResolution;\n" + entry["shader"]
            effect = skia.RuntimeEffect.MakeForShader(code)
            if effect is None:
                raise ValueError("shader does not compile")
            names = [effect.uniforms()[i].name for i in range(len(effect.uniforms()))]
            data = []
            for name in names:
                if name == "iResolution":
                    data += [w * PX, h * PX, 1.0]
                elif name == "audioLow":
                    data += list(inputs.get(entry["ports"][0], (0, 0, 0, 0)))
                elif name == "audioMedium":
                    data += list(inputs.get(entry["ports"][1], (0, 0, 0, 0)))
            import struct
            blob = skia.Data.MakeWithCopy(struct.pack(f"{len(data)}f", *data))
            shader = effect.makeShader(blob)
            canvas.save()
            canvas.translate(rx, ry)
            canvas.scale(SCALE, SCALE)
            canvas.clipRect(skia.Rect(0, 0, w * PX, h * PX))
            canvas.drawPaint(skia.Paint(Shader=shader))
            canvas.restore()
        elif cid == 1719:
            if not _visible(entry, values):
                continue
            markup = entry["fields"]["svg_data#6259"]["value"]
            vb = [float(n) for n in re.search(r'viewBox="([^"]+)"', markup).group(1).split()]
            sized = markup.replace("<svg ", f'<svg width="{vb[2]}" height="{vb[3]}" ', 1)
            dom = skia.SVGDOM.MakeFromStream(skia.MemoryStream(sized.encode()))
            canvas.save()
            canvas.translate(rx + (rw - vb[2] * SCALE) / 2, ry + (rh - vb[3] * SCALE) / 2)
            canvas.scale(SCALE, SCALE)
            dom.render(canvas)
            # Skia's SVG reader here draws no <text> (no font manager), so draw it directly.
            for attrs, words in re.findall(r"<text([^>]*)>([^<]*)</text>", markup):
                get = dict(re.findall(r'([\w-]+)="([^"]*)"', attrs))
                tfont = skia.Font(skia.Typeface("Arial"), float(get["font-size"]))
                width = tfont.measureText(words)
                tx = float(get["x"]) - {"start": 0, "middle": width / 2, "end": width}[get.get("text-anchor", "start")]
                colour = get["fill"].lstrip("#")
                tpaint = skia.Paint(Color=skia.Color(*(int(colour[i:i + 2], 16) for i in (0, 2, 4))), AntiAlias=True)
                canvas.drawString(words, tx, float(get["y"]), tfont, tpaint)
            canvas.restore()
        else:
            canvas.drawRect(skia.Rect(rx + 0.5, ry + 0.5, rx + rw - 0.5, ry + rh - 0.5), outline)
            text = {1687: "knob", 1714: "popup", 1762: "name", 1880: "trigger"}.get(cid, str(cid))
            if cid == 1687:   # drawn at its size (layout.KNOB_UNITS), top centre of its rect
                size = entry["fields"].get("knob_size#6223", {}).get("value", 1)
                r = KNOB_UNITS[size] * k / 2 - 1
                canvas.drawCircle(rx + rw / 2, ry + r + 1, r, outline)
            if entry["model"] is not None and id(entry["model"]) in labels:
                text = labels[id(entry["model"])]
            canvas.drawString(text, rx + 3, ry + rh - 4, font, ink)
    surface.makeImageSnapshot().save(target, skia.kPNG)
