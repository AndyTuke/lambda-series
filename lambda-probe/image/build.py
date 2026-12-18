#!/usr/bin/env python3
"""Builds Probe Image: can a modulator panel show an image item (class 1719) with inline SVG?

One output and the Offset knob as usual, plus our own hand-drawn SVGs (nothing upstream):
- Main (the collapsed slot): a strip of three triangles along the bottom.
- Detail (expanded, 35 x 53): the strip, a big circle-and-ramp drawing, the drawing placed
  before a knob in the same cell (under it?) and after a knob (over it?).
Only svg_data is set (its type is known from Blueprint's PANEL018 lint). Probe Image Color
(../image-color) adds the guessed colour, opacity and scale fields; if only that one fails to
load, the guess was wrong.
"""
import copy
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "lambda-common"))
import modulator_build  # noqa: E402

m, v = modulator_build.m, modulator_build.v

SVG_NS = 'xmlns="http://www.w3.org/2000/svg"'
STRIP = (f'<svg {SVG_NS} width="24" height="8" viewBox="0 0 24 8">'
         '<path d="M0 8 L4 0 L8 8 Z M8 8 L12 0 L16 8 Z M16 8 L20 0 L24 8 Z" fill="#ffffff"/></svg>')
BIG = (f'<svg {SVG_NS} width="48" height="48" viewBox="0 0 48 48">'
       '<circle cx="24" cy="24" r="22" fill="none" stroke="#ffffff" stroke-width="2"/>'
       '<path d="M6 36 L18 10 L42 36" fill="none" stroke="#ffcc00" stroke-width="3"/></svg>')
BIG_CURRENT = BIG.replace('stroke="#ffffff"', 'stroke="currentColor"')


def make_extend(tinted: bool):
    """tinted: also set the guessed color (Byte), opacity and scale (Double) fields."""
    def extend(body, main, items, pending, control, **_):
        def image(svg, rect, extra=None):
            fields = {"filename#6258": v("String", ""), "svg_data#6259": v("String", svg)}
            if tinted and extra:
                fields.update(extra)
            item = m.panel_item(1719, "image_panel_item", None, pending, fields)
            item["fields"]["layout_settings#6226"] = v("Object", m.layout(*rect))
            return {"Object": item}

        def label(text, rect):
            item = m.panel_item(1683, "label_panel_item", None, pending, {
                "text#6219": v("String", text), "color#6520": v("Byte", 6),
                "horizontal_alignment#6400": v("Byte", 0), "vertical_alignment#6401": v("Byte", 1),
                "font#7188": v("Byte", 0)})
            item["fields"]["layout_settings#6226"] = v("Object", m.layout(*rect))
            return {"Object": item}

        def knob(rect):
            item = m.panel_item(1687, "knob_panel_item", control, pending, {
                "attribute_id#11012": v("Byte", 255), "title#6241": v("String", "Offset"),
                "knob_size#6223": v("Byte", 1), "knob_style#7055": v("Byte", 3),
                "label_color#7056": v("Int16", 6), "pie_color#7057": v("Int16", 6),
                "show_value_popup#10569": v("Bool", True), "show_value_popup_above#12359": v("Bool", False)})
            item["fields"]["layout_settings#6226"] = v("Object", m.layout(*rect))
            return {"Object": item}

        # Main: the strip in the free bottom rows.
        items.append(image(STRIP, (0, 15, 17, 2), {"color#6521": v("Byte", 0)}))

        # Detail.
        big = BIG_CURRENT if tinted else BIG
        detail_items = [
            label("A strip", (1, 1, 12, 3)),
            image(STRIP, (1, 4, 6, 2), {"color#6521": v("Byte", 0)}),
            label("B big", (1, 7, 12, 3)),
            image(big, (1, 10, 12, 12), {"color#6521": v("Byte", 6)}),
            label("C image then knob", (15, 7, 19, 3)),
            image(BIG, (15, 10, 9, 8), {"opacity#6768": v("Double", 0.5)}),
            knob((15, 10, 9, 8)),
            label("D knob then image", (15, 20, 19, 3)),
            knob((15, 23, 9, 8)),
            image(BIG, (15, 23, 9, 8), {"scale#6767": v("Double", 2.0)}),
        ]
        detail = copy.deepcopy(main)
        detail["fields"]["root_item#6212"]["value"]["fields"]["items#6221"] = v("ObjectList", detail_items)
        detail["fields"].update({"name#6211": v("String", "Detail"), "width#6232": v("Byte", 35),
                                 "height#6233": v("Byte", 53)})
        body["fields"]["panels#6213"]["value"].append({"Object": detail})
        reference = v("ObjectRef", 0)
        body["fields"]["detail_panel#6695"] = reference
        pending.append((reference, detail))
    return extend


if __name__ == "__main__":
    modulator_build.main(Path(__file__).resolve().parent, 1, extend=make_extend(False))
