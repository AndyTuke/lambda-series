#!/usr/bin/env python3
"""Probes for mode selectors that could replace popups (Andy: "a graphic like on the original").

Each probe has one output, the Offset knob, and a three-entry choice "Mode" (AD, Loop, AR) with
a popup for reference on the expanded (Detail) panel. VARIANT picks what else is tried:

  buttons  Probe Buttons: a button group chooser (class 1712) bound to Mode, horizontal and
           vertical; and a button group with our own SVG triangles placed over each button
           (do the images draw on top, and do clicks still reach the buttons?).
           The 1712 field types are guesses (Bool, Byte, Int16 colour as the popup's).
  lit      Probe Lit: the original's look without new field types: three dim symbols and three
           bright ones, each bright one visible only while Mode has its value (a panel
           expression on is_visible, as Polarity's Key Quantizer uses).

The drawings are ours (triangles and lines), nothing from upstream.
"""
import copy
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "lambda-common"))
import modulator_build  # noqa: E402

m, v, obj = modulator_build.m, modulator_build.v, modulator_build.obj

NS = 'xmlns="http://www.w3.org/2000/svg"'
# Three symbols of our own: a rise-fall, a zigzag, a plateau. 24 x 12.
SHAPES = ["M2 11 L8 2 L22 11", "M2 11 L7 2 L12 11 L17 2 L22 11", "M2 11 L6 2 L16 2 L22 11"]


def svg(path: str, colour: str, width: float) -> str:
    return (f'<svg {NS} width="24" height="12" viewBox="0 0 24 12">'
            f'<path d="{path}" fill="none" stroke="{colour}" stroke-width="{width}"/></svg>')


def mode_choice() -> dict:
    return obj(180, "indexed_value_atom", {
        "settings#6194": v("Object", m.settings()),
        "channel_count#607": v("Byte", 0), "oversampling#608": v("Byte", 0),
        "preset_identifier#701": v("String", "MODE"),
        "name#374": v("String", "Mode"), "short_name#821": v("String", "Mode"),
        "should_inherit_name#10561": v("Bool", False),
        "value_type#702": v("Object", obj(155, "indexed_value_type", {
            "items#393": v("ObjectList", [{"Object": obj(258, "indexed_value_item", {
                "id#650": v("Byte", i), "name#651": v("String", name),
                "icon#9823": v("String", ""), "description#9824": v("String", ""),
                "deprecated#10795": v("Bool", False)})} for i, name in enumerate(("AD", "Loop", "AR"))]),
            "default_value#6958": v("Byte", 0), "is_periodic#16667": v("Bool", False)})),
        "allow_automation#7489": v("Bool", True),
        "allow_modulation#7490": v("Bool", False), "value#457": v("Byte", 0),
    })


def make_extend(variant: str):
    def extend(body, main, items, pending, control, **_):
        mode = mode_choice()
        body["fields"]["child_components#173"]["value"].insert(0, {"Object": mode})
        detail_items, expressions = [], []

        def place(cid, name, model, rect, fields):
            item = m.panel_item(cid, name, model, pending, fields)
            item["fields"]["layout_settings#6226"] = v("Object", m.layout(*rect))
            detail_items.append({"Object": item})
            return item

        def label(text, rect):
            place(1683, "label_panel_item", None, rect, {
                "text#6219": v("String", text), "color#6520": v("Byte", 6),
                "horizontal_alignment#6400": v("Byte", 0), "vertical_alignment#6401": v("Byte", 1),
                "font#7188": v("Byte", 0)})

        def image(markup, rect):
            return place(1719, "image_panel_item", None, rect, {
                "filename#6258": v("String", ""), "svg_data#6259": v("String", markup)})

        def buttons(rect, horizontal):
            place(1712, "button_group_chooser_panel_item", mode, rect, {
                "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
                "is_horizontal#6255": v("Bool", horizontal), "break_count#6256": v("Byte", 0),
                "label_style#6257": v("Byte", 0), "button_style#7548": v("Byte", 0),
                "color#10143": v("Int16", 6)})

        label("Popup", (0, 0, 12, 3))
        place(1714, "popup_chooser_panel_item", mode, (0, 3, 12, 3), {
            "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
            "label_style#6262": v("Byte", 0), "style#6266": v("Byte", 7), "color#7528": v("Int16", 6)})

        if variant == "buttons":
            label("A row", (0, 8, 20, 3))
            buttons((0, 11, 24, 4), True)
            label("B column", (26, 8, 9, 3))
            buttons((26, 11, 8, 12), False)
            label("C images on buttons", (0, 17, 24, 3))
            buttons((0, 20, 24, 4), True)
            for i, shape in enumerate(SHAPES):
                image(svg(shape, "#ffffff", 1.5), (i * 8, 20, 8, 4))
        else:
            label("Lit symbol follows Mode", (0, 8, 30, 3))
            for i, shape in enumerate(SHAPES):
                rect = (i * 8, 11, 8, 4)
                image(svg(shape, "#666666", 1.0), rect)
                lit = image(svg(shape, "#ffcc00", 2.0), rect)
                lit["fields"]["is_visible#6309"] = v("Bool", i == 0)
                reference = v("ObjectRef", 0)
                pending.append((reference, lit))
                expressions.append({"Object": obj(1728, "panel_expression", {
                    "expression#6274": v("String", f"MODE == {i}"),
                    "attribute_id#6316": v("Int16", 6309), "panel_item#6275": reference})})

        detail = copy.deepcopy(main)
        detail["fields"]["root_item#6212"]["value"]["fields"]["items#6221"] = v("ObjectList", detail_items)
        detail["fields"].update({"name#6211": v("String", "Detail"), "width#6232": v("Byte", 35),
                                 "height#6233": v("Byte", 53),
                                 "expressions#6277": v("ObjectList", expressions)})
        body["fields"]["panels#6213"]["value"].append({"Object": detail})
        reference = v("ObjectRef", 0)
        body["fields"]["detail_panel#6695"] = reference
        pending.append((reference, detail))
    return extend
