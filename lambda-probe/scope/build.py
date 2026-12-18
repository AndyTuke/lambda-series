#!/usr/bin/env python3
"""Builds Probe Scope: an animated display like Bitwig's Curves, and a button that opens a
larger panel.

- Main (the collapsed slot): the usual name field and arrow on top, then a live drawing in
  place of the Offset knob, with a popup-panel button over it (does clicking it open "Big"?).
- Detail (expanded): a larger drawing, the Offset knob (it moves the peak), and a "Big" button.
- Big (72 x 53): a large drawing, shown by either button (in a resizable window, like Curves?).

Each surface has its own drawing component (scope.sksl), all fed from the core's `display`
output, the four-lane vector Blueprint's AUTHORING.md requires. Untested in a modulator.
"""
import copy
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-common"))
import modulator_build  # noqa: E402
from devices.common.panel_helpers import connection as empty_connection  # noqa: E402

m, v, obj = modulator_build.m, modulator_build.v, modulator_build.obj
SHADER = (HERE / "scope.sksl").read_text(encoding="utf-8")


def make_extend(resize=None):
    """resize: None (Probe Scope), "grid" (Big gets the resizeable flags) or "surface"
    (the flags, and the drawing surface is Big's root item, with no grid around it) or
    "expand" (as surface, and the expand arrow opens Big instead of Detail)."""
    return lambda **kw: extend(resize=resize, **kw)


def extend(body, main, items, pending, control, core, resize=None, **_):
    def drawing():
        component = obj(5512, "", {
            "settings#6194": v("Object", m.settings(0, 0, [m.connection(core, pending, 1),
                                                           *(empty_connection() for _ in range(8))])),
            "channel_count#607": v("Byte", 0), "name#374": v("String", ""),
            "prevent_parent_from_sleeping#11002": v("Bool", False),
            "preset_identifier#701": v("String", "PANEL_DRAWING"), "#16316": v("WideString", SHADER)})
        children = body["fields"]["child_components#173"]["value"]
        children.append({"Object": component})  # after the core, its source
        return component

    def item(cid, name, model, rect, fields=None):
        result = m.panel_item(cid, name, model, pending, fields or {})
        result["fields"]["layout_settings#6226"] = v("Object", m.layout(*rect))
        return {"Object": result}

    def surface(rect):
        return item(5517, "", drawing(), rect)

    def opener(rect, panel, title, owns=False):
        # Bitwig only resolves a reference to an object it has already read, so the first
        # opener (in Main, read before the panel list goes on) owns the panel it opens.
        result = item(1726, "popup_panel_button_panel_item", None, rect, {"title#6241": v("String", title)})
        if owns:
            result["Object"]["fields"]["panel_to_show#6270"] = v("Object", panel)
            return result
        reference = v("ObjectRef", 0)
        result["Object"]["fields"]["panel_to_show#6270"] = reference
        pending.append((reference, panel))
        return result

    def new_panel(name, width, height, panel_items):
        panel = copy.deepcopy(main)
        panel["fields"]["root_item#6212"]["value"]["fields"]["items#6221"] = v("ObjectList", panel_items)
        panel["fields"].update({"name#6211": v("String", name), "width#6232": v("Byte", width),
                                "height#6233": v("Byte", height), "expressions#6277": v("ObjectList", [])})
        return panel

    bare = resize in ("surface", "expand")  # the drawing surface is the panel's root
    big = new_panel("Big", 72, 53, [] if bare else [surface((0, 0, 72, 53))])
    if resize:
        # Field names from the codec's public names list ("panel width resizeable flag").
        big["fields"]["width_is_resizeable#10404"] = v("Bool", True)
        big["fields"]["height_is_resizeable#10405"] = v("Bool", True)
    if bare:
        big["fields"]["root_item#6212"] = v("Object", surface((0, 0, 72, 53))["Object"])

    # Main: keep the name field and arrow (rows 0 to 3); a drawing and its opener below.
    del items[2:]
    items.append(surface((0, 4, 17, 13)))
    items.append(opener((0, 4, 17, 13), big, "", owns=True))

    knob = item(1687, "knob_panel_item", control, (1, 33, 9, 8), {
        "attribute_id#11012": v("Byte", 255), "title#6241": v("String", "Peak"),
        "knob_size#6223": v("Byte", 1), "knob_style#7055": v("Byte", 3),
        "label_color#7056": v("Int16", 6), "pie_color#7057": v("Int16", 6),
        "show_value_popup#10569": v("Bool", True), "show_value_popup_above#12359": v("Bool", False)})
    detail = new_panel("Detail", 35, 53, [surface((0, 0, 35, 30)), knob, opener((20, 34, 12, 4), big, "Big")])

    class ListRef(dict):
        """A panel-list entry that only refers to its panel; resolve() fills it in."""
        def __setitem__(self, key, value):
            super().__setitem__("ObjectRef" if key == "value" else key, value)

    big_entry = ListRef(ObjectRef=0)
    pending.append((big_entry, big))
    panels = body["fields"]["panels#6213"]["value"]
    panels += [big_entry, {"Object": detail}]  # Main (owns Big), Big, then Detail
    reference = v("ObjectRef", 0)
    body["fields"]["detail_panel#6695"] = reference
    # "expand": the expand arrow points at the resizeable Big panel instead of Detail.
    pending.append((reference, big if resize == "expand" else detail))


if __name__ == "__main__":
    modulator_build.main(HERE, 1, extend=make_extend(), extra_outputs=1)
