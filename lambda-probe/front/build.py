#!/usr/bin/env python3
"""Builds Probe Front Panel (Andy: the slot shows the four arrows and the pop-out icon only, no
expand arrow; the icon opens the whole front panel as a window).

- Main (the slot): four mapping arrows and a pop-out button. No detail panel, so does
  Bitwig drop the expand arrow?
- Front (opened by the pop-out button): which panel items work in the window. A drawing
  behind everything, then the Offset knob, a popup and a button group bound to Mode, lit
  symbols that follow Mode, an SVG image and a second live drawing on top.

SIZE picks the window: "wide" is 72 x 53 (a device panel); "tall" is 48 x 90, to see whether a
panel taller than a device panel is allowed (the original module is tall and narrow).
Everything is placed within 46 x 42, so both sizes use the same rects.
"""
import importlib.util
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-common"))
import modulator_build  # noqa: E402


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


scope = load("probe_scope_build", HERE.parent / "scope" / "build.py")
selector = load("probe_selector_build", HERE.parent / "selector" / "build.py")
m, v, obj = modulator_build.m, modulator_build.v, modulator_build.obj
SIZES = {"wide": (72, 53), "tall": (48, 90)}


def make_extend(size):
    width, height = SIZES[size]

    def extend(body, main, items, pending, control, core, **_):
        mode = selector.mode_choice()
        body["fields"]["child_components#173"]["value"].insert(0, {"Object": mode})

        def drawing():
            component = obj(5512, "", {
                "settings#6194": v("Object", m.settings(0, 0, [
                    m.connection(core, pending, 4),
                    *(scope.empty_connection() for _ in range(8))])),
                "channel_count#607": v("Byte", 0), "name#374": v("String", ""),
                "prevent_parent_from_sleeping#11002": v("Bool", False),
                "preset_identifier#701": v("String", "PANEL_DRAWING"),
                "#16316": v("WideString", scope.SHADER)})
            body["fields"]["child_components#173"]["value"].append({"Object": component})
            return component

        front_items, expressions = [], []

        def place(cid, name, model, rect, fields=None):
            item = m.panel_item(cid, name, model, pending, fields or {})
            item["fields"]["layout_settings#6226"] = v("Object", m.layout(*rect))
            front_items.append({"Object": item})
            return item

        def label(text, rect):
            place(1683, "label_panel_item", None, rect, {
                "text#6219": v("String", text), "color#6520": v("Byte", 6),
                "horizontal_alignment#6400": v("Byte", 0), "vertical_alignment#6401": v("Byte", 1),
                "font#7188": v("Byte", 0)})

        def image(markup, rect):
            return place(1719, "image_panel_item", None, rect, {
                "filename#6258": v("String", ""), "svg_data#6259": v("String", markup)})

        # A drawing behind everything: do controls on top of it draw and take clicks?
        place(5517, "", drawing(), (0, 0, width, height))
        label("Offset", (2, 2, 12, 3))
        place(1687, "knob_panel_item", control, (2, 5, 10, 8), {
            "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""),
            "knob_size#6223": v("Byte", 1), "knob_style#7055": v("Byte", 3),
            "label_color#7056": v("Int16", 6), "pie_color#7057": v("Int16", 6),
            "show_value_popup#10569": v("Bool", True), "show_value_popup_above#12359": v("Bool", False)})
        label("Popup", (16, 2, 14, 3))
        place(1714, "popup_chooser_panel_item", mode, (16, 5, 14, 3), {
            "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
            "label_style#6262": v("Byte", 0), "style#6266": v("Byte", 7), "color#7528": v("Int16", 6)})
        label("Buttons and lit symbols", (16, 10, 28, 3))
        place(1712, "button_group_chooser_panel_item", mode, (16, 13, 24, 4), {
            "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
            "is_horizontal#6255": v("Bool", True), "break_count#6256": v("Byte", 0),
            "label_style#6257": v("Byte", 0), "button_style#7548": v("Byte", 0),
            "color#10143": v("Int16", 6)})
        for i, shape in enumerate(selector.SHAPES):
            rect = (16 + i * 8, 18, 8, 4)
            image(selector.svg(shape, "#666666", 1.0), rect)
            lit = image(selector.svg(shape, "#ffcc00", 2.0), rect)
            lit["fields"]["is_visible#6309"] = v("Bool", i == 0)
            reference = v("ObjectRef", 0)
            pending.append((reference, lit))
            expressions.append({"Object": obj(1728, "panel_expression", {
                "expression#6274": v("String", f"MODE == {i}"),
                "attribute_id#6316": v("Int16", 6309), "panel_item#6275": reference})})
        big_symbol = ('<svg xmlns="http://www.w3.org/2000/svg" width="48" height="48" viewBox="0 0 48 48">'
                      '<circle cx="24" cy="24" r="21" fill="#202020" stroke="#ffffff" stroke-width="2"/>'
                      '<path d="M8 34 L18 12 L40 34" fill="none" stroke="#ffcc00" stroke-width="3"/></svg>')
        image(big_symbol, (2, 24, 16, 16))
        place(5517, "", drawing(), (20, 24, 26, 16))  # a second live drawing, on top

        front = scope.copy.deepcopy(main)
        front["fields"]["root_item#6212"]["value"]["fields"]["items#6221"] = v("ObjectList", front_items)
        front["fields"].update({"name#6211": v("String", "Front"), "width#6232": v("Byte", width),
                                "height#6233": v("Byte", height),
                                "expressions#6277": v("ObjectList", expressions)})

        # The slot: the four arrows (2 x 2) and the pop-out button that owns Front.
        arrows = [entry for entry in items if entry["Object"]["class_id"] == 1717]
        for i, arrow in enumerate(arrows):
            arrow["Object"]["fields"]["layout_settings#6226"] = v(
                "Object", m.layout((i % 2) * 9, (i // 2) * 6, 8, 5))
        opener = m.panel_item(1726, "popup_panel_button_panel_item", None, pending,
                              {"title#6241": v("String", "")})
        opener["fields"]["layout_settings#6226"] = v("Object", m.layout(0, 12, 17, 5))
        opener["fields"]["panel_to_show#6270"] = v("Object", front)
        items[:] = [*arrows, {"Object": opener}]

        class ListRef(dict):
            def __setitem__(self, key, value):
                super().__setitem__("ObjectRef" if key == "value" else key, value)

        entry = ListRef(ObjectRef=0)
        pending.append((entry, front))
        body["fields"]["panels#6213"]["value"].append(entry)
        # No detail_panel: the root keeps its NullObject, so is there an expand arrow?

    return extend


if __name__ == "__main__":
    modulator_build.main(HERE, 4, extend=make_extend("wide"), extra_outputs=1)
