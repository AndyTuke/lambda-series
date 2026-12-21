"""Shared panel pieces for λ devices. Each one is a pattern proven live on Bitwig 6.1.10 (see
docs/nitro-notes.md); use these rather than writing panel objects by hand in a device.

    window = panel.Window(body, pending, 48, 60)       # the ↗ pop-out window's contents
    window.plate()                                      # dark grey plate (a drawing: fills exactly)
    window.drawing(shader, core, 4, (4, 5, 40, 32))     # a live SkSL drawing fed from core output 4
    window.text((2, 1, 44, 4), "TITLE", size_px=9)      # SVG text, 4 px per grid unit
    window.knob(control, (20, 28, 8, 6))
    front = window.panel(main)
    panel.pop_out_slot(body, items, pending, front)     # slot: 4 arrows and the ↗ button

Rules learnt the hard way:
- Bitwig resolves a reference only to an object it has already read. The first user of an
  object owns it inline; later users refer back (`refer`, `ListRef`). modulator_build's
  check_read_order refuses a forward reference at build time.
- An SVG image is drawn at its viewBox size in px (about 4 px per grid unit), centred in its rect,
  never scaled. Keep SVGs small (legends, symbols); draw anything window-sized as a shader.
- Click targets (triggers) go UNDER a drawing in item order: clicks pass through drawings.
"""
from __future__ import annotations

import copy
from pathlib import Path
import tempfile

import modulator_build
import compiler_profiles  # noqa: E402  (Blueprint scripts, on the path via modulator_build)
from devices.common.hybrid_controls import compiled_ports, make_port  # noqa: E402
from devices.common.panel_helpers import connection as empty_connection  # noqa: E402

m, v, obj = modulator_build.m, modulator_build.v, modulator_build.obj
CORE = Path(__file__).resolve().parents[1]
NS = 'xmlns="http://www.w3.org/2000/svg"'
PX = 4                                          # SVG px per grid unit
SETTING_COLOURS = ("#33ff55", "#ffaa00", "#ff3322")  # a 3-way setting: green, amber, red
LEGEND, DIM = "#C8C8C8", "#8A8C92"              # legend text on the plate; secondary text


def shader(name: str) -> str:
    """A shared shader from lambda-core/sksl."""
    return (CORE / "sksl" / name).read_text(encoding="utf-8")


class ListRef(dict):
    """A list entry that refers back to an object read earlier ({"ObjectRef": n}). Goes into
    `pending` like a field reference; modulator.py fills in the number."""
    def __setitem__(self, key, value):
        super().__setitem__("ObjectRef" if key == "value" else key, value)


def list_ref(pending: list, target: dict) -> ListRef:
    entry = ListRef(ObjectRef=0)
    pending.append((entry, target))
    return entry


def refer(pending: list, target: dict) -> dict:
    """A field reference back to `target`."""
    reference = v("ObjectRef", 0)
    pending.append((reference, target))
    return reference


# ---- atoms (parameters and buttons) ----------------------------------------------------------

def choice(identifier: str, name: str, entries, default: int = 0) -> dict:
    """A choice parameter (indexed_value_atom 180), as in Polarity's Key Quantizer."""
    return obj(180, "indexed_value_atom", {
        "settings#6194": v("Object", m.settings()),
        "channel_count#607": v("Byte", 0), "oversampling#608": v("Byte", 0),
        "preset_identifier#701": v("String", identifier),
        "name#374": v("String", name), "short_name#821": v("String", name),
        "should_inherit_name#10561": v("Bool", False),
        "value_type#702": v("Object", obj(155, "indexed_value_type", {
            "items#393": v("ObjectList", [{"Object": obj(258, "indexed_value_item", {
                "id#650": v("Byte", i), "name#651": v("String", entry),
                "icon#9823": v("String", ""), "description#9824": v("String", ""),
                "deprecated#10795": v("Bool", False)})} for i, entry in enumerate(entries)]),
            "default_value#6958": v("Byte", default), "is_periodic#16667": v("Bool", False)})),
        "allow_automation#7489": v("Bool", True),
        "allow_modulation#7490": v("Bool", False), "value#457": v("Byte", default),
    })


def settable(control: dict, identifier: str, name: str, low: float, high: float) -> dict:
    """A decimal parameter a Nitro core can write (settable_decimal_value_atom 2037), made from
    the device's Offset knob atom. Wire the writer with `writes(param, core, port, pending)`."""
    param = copy.deepcopy(control)
    param["class_id"], param["class_name"] = 2037, "settable_decimal_value_atom"
    param["fields"].update({"preset_identifier#701": v("String", identifier),
                            "name#374": v("String", name), "short_name#821": v("String", name),
                            "allow_modulation#7490": v("Bool", False), "value#712": v("Double", low)})
    param["fields"]["value_type#702"]["value"]["fields"].update({
        "min#292": v("Double", low), "max#293": v("Double", high), "default_value#891": v("Double", low),
        "value_origin#3014": v("Byte", 0), "unit#296": v("Byte", 0)})
    return param


def writes(param: dict, core: dict, port: int, pending: list) -> None:
    """`core`'s event output `port` (`send x value;`) sets `param`."""
    param["fields"]["settings#6194"]["value"] = m.settings(0, 0, [m.connection(core, pending, port)])


def trigger_atom(identifier: str, name: str, short_name: str) -> dict:
    """A momentary button (trigger_value_atom 239). Wire it to an `event_inport void` of a core;
    show it with Window.trigger, under the drawing that is its picture."""
    return obj(239, "trigger_value_atom", {
        "settings#6194": v("Object", m.settings()),
        "channel_count#607": v("Byte", 0), "oversampling#608": v("Byte", 0),
        "preset_identifier#701": v("String", identifier),
        "name#374": v("String", name), "short_name#821": v("String", short_name)})


def extra_core(core: dict, source: Path, profile: dict, port: dict) -> dict:
    """A second Nitro core compiled from `source`, made from the device's own core. Set its
    inputs with `m.settings(0, 0, wires)` (wires in its inports' declared order)."""
    inputs = modulator_build.BLUEPRINT / "local/host-tools/windows-x86_64-bitwig-6.1.10/compiler-inputs.json"
    with tempfile.TemporaryDirectory(prefix="core-", dir=r"D:\Dev\tmp") as scratch:
        compiler_profiles.compile_source(source, Path(scratch) / "core.bin", inputs)
        binary = (Path(scratch) / "core.bin").read_bytes()
    _, signature = compiled_ports(compiler_profiles.unpack_ast(binary, profile))
    result = copy.deepcopy(core)
    result["fields"]["code_storage#10421"] = v("ByteArray", list(b"\0" + binary))
    for incoming, key in ((True, "nitro_inputs#15756"), (False, "nitro_outputs#15757")):
        result["fields"][key] = v("ObjectList", [make_port(port, entry) for entry in signature[incoming]])
    return result


# ---- the pop-out window -----------------------------------------------------------------------

class Window:
    """The contents of a panel: items in drawing order (later items draw on top)."""

    def __init__(self, body: dict, pending: list, width: int, height: int, children: list | None = None):
        """`children`: the list the drawing components go in (default: the body's child list)."""
        self.pending, self.width, self.height = pending, width, height
        self.children = body["fields"]["child_components#173"]["value"] if children is None else children
        self.items, self.expressions = [], []
        self.record = []   # what was placed, for preview.py: {"cid", "rect", "model", "fields", ...}
        self.drawings = 0  # drawings made so far; each gets its own preset identifier

    def place(self, cid: int, name: str, model, rect, fields=None) -> dict:
        item = m.panel_item(cid, name, model, self.pending, fields or {})
        item["fields"]["layout_settings#6226"] = v("Object", m.layout(*rect))
        self.items.append({"Object": item})
        self.record.append({"cid": cid, "rect": tuple(rect), "model": model, "fields": fields or {}, "item": item})
        return item

    def drawing(self, code: str, source: dict, port: int, rect, second: int | None = None,
                extra: list | None = None) -> dict:
        """A live SkSL drawing (5512, shown by surface 5517). Its first input, `audioLow`, is
        `source`'s output `port` (an f32<4>); `second`, another output of `source`, becomes
        `audioMedium` (as in Polarity's Step Sequencer). `extra`: more (core, port) inputs, in
        the next slots, which give those cores a consumer. Transparent where it returns half4(0).
        Each drawing gets its own preset identifier (PANEL_DRAWING_1, _2, ...): with the
        blueprint's one shared "PANEL_DRAWING", only the last drawing survived save and reload
        (Probe Draw Reload, λ Ebb rev 14 and 16, 2026-12-21)."""
        self.drawings += 1
        wires = [m.connection(source, self.pending, port)]
        if second is not None:
            wires.append(m.connection(source, self.pending, second))
        for core, out in extra or []:
            wires.append(m.connection(core, self.pending, out))
        component = obj(5512, "", {
            "settings#6194": v("Object", m.settings(0, 0, [
                *wires, *(empty_connection() for _ in range(9 - len(wires)))])),
            "channel_count#607": v("Byte", 0), "name#374": v("String", ""),
            "prevent_parent_from_sleeping#11002": v("Bool", False),
            "preset_identifier#701": v("String", f"PANEL_DRAWING_{self.drawings}"),
            "#16316": v("WideString", code)})
        self.children.append({"Object": component})  # after its source
        self.place(5517, "", component, rect)
        self.record[-1].update(shader=code, ports=(port, second))
        return component

    def plate(self, source: dict, port: int, extra: list | None = None) -> dict:
        """The dark grey λ plate over the whole window (lambda-core/sksl/plate.sksl)."""
        return self.drawing(shader("plate.sksl"), source, port, (0, 0, self.width, self.height), extra=extra)

    def image(self, markup: str, rect) -> dict:
        return self.place(1719, "image_panel_item", None, rect, {
            "filename#6258": v("String", ""), "svg_data#6259": v("String", markup)})

    def text(self, rect, parts, colour: str = LEGEND, size_px: float = 7, align: str = "middle") -> dict:
        """SVG text in `rect`, vertically centred. `parts` is a string, or [(text, colour)]
        spread evenly across the rect (a colour-coded legend). `align`: start, middle or end."""
        if isinstance(parts, str):
            parts = [(parts, colour)]
        _, _, w, h = rect
        step = w * PX / len(parts)
        anchor = {"start": 0.0, "middle": 0.5, "end": 1.0}[align]
        spans = "".join(f'<text x="{step * (i + anchor)}" y="{h * PX * 0.7}" fill="{c}" font-size="{size_px}" '
                        f'font-family="sans-serif" text-anchor="{align}">{t}</text>'
                        for i, (t, c) in enumerate(parts))
        return self.image(f'<svg {NS} viewBox="0 0 {w * PX} {h * PX}">{spans}</svg>', rect)

    def symbol(self, path: Path, rect, recolour: dict | None = None, fill: float = 1.0) -> dict:
        """An SVG file (any viewBox) scaled to fit `rect` (times `fill`), centred, aspect kept.
        `recolour`: {old colour: new colour} applied to its markup."""
        import re
        markup = path.read_text(encoding="utf-8")
        vx, vy, vw, vh = (float(n) for n in re.search(r'viewBox="([^"]+)"', markup).group(1).split())
        inner = re.search(r"<svg[^>]*>(.*)</svg>", markup, re.S).group(1)
        for old, new in (recolour or {}).items():
            inner = inner.replace(old, new)
        _, _, w, h = rect
        s = min(w * PX / vw, h * PX / vh) * fill
        tx, ty = (w * PX - vw * s) / 2 - vx * s, (h * PX - vh * s) / 2 - vy * s
        return self.image(f'<svg {NS} viewBox="0 0 {w * PX} {h * PX}"><g transform="translate({tx:.3f} {ty:.3f}) '
                          f'scale({s:.4f})">{inner}</g></svg>', rect)

    def led(self, model: dict, rect, colours: dict) -> None:
        """An LED ring for a choice (preset id `model`'s): dark, and lit in colours[value] while
        the choice has that value (values missing from `colours` leave it dark)."""
        identifier = model["fields"]["preset_identifier#701"]["value"]
        current = model["fields"].get("value#457", model["fields"].get("value#712", {})).get("value")
        self.led_when(rect, [(colour, f"{identifier} == {value}", value == current)
                             for value, colour in colours.items()])

    def led_when(self, rect, lit: list) -> None:
        """An LED ring: dark, and lit in each (colour, show-when test, lit at first) while its test
        holds. Tests may use > < == && || * and brackets (Probes Expr 1-8); not floor, % or &
        (never true); avoid negative numbers (suspected cause of "Unsupported type used in
        expression: double")."""
        _, _, w, h = rect
        c, r = w * PX / 2, min(w, h) * PX * 0.32
        vb = f'viewBox="0 0 {w * PX} {h * PX}"'
        self.image(f'<svg {NS} {vb}><circle cx="{c}" cy="{h * PX / 2}" r="{r}" fill="#26272b" stroke="#55575C" '
                   f'stroke-width="2"/></svg>', rect)
        for colour, condition, initially in lit:
            ring = self.image(f'<svg {NS} {vb}><circle cx="{c}" cy="{h * PX / 2}" r="{r + 1.5}" fill="none" '
                              f'stroke="{colour}" stroke-opacity="0.35" stroke-width="4"/><circle cx="{c}" '
                              f'cy="{h * PX / 2}" r="{r}" fill="#26272b" stroke="{colour}" stroke-width="2.5"/>'
                              f'<circle cx="{c}" cy="{h * PX / 2}" r="{r * 0.35}" fill="{colour}" fill-opacity="0.5"/></svg>', rect)
            self.shown_when(ring, condition, initially)

    def knob(self, model: dict, rect, size: int = 1) -> dict:
        """A knob. `size` 0 to 3 sets how big it draws, not the rect (Probe Big Window): about
        8, 6, 10 and 15 grid units across, ring included (layout.KNOB_UNITS). It sits at the top
        centre of its rect and spills out of one that is too small."""
        return self.place(1687, "knob_panel_item", model, rect, {
            "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""),
            "knob_size#6223": v("Byte", size), "knob_style#7055": v("Byte", 3),
            "label_color#7056": v("Int16", 6), "pie_color#7057": v("Int16", 6),
            "show_value_popup#10569": v("Bool", True), "show_value_popup_above#12359": v("Bool", False)})

    def popup(self, model: dict, rect, style: int = 7) -> dict:
        """A choice popup. Styles: 7 normal, 6 a ◀ ▶ stepper, 3 plain text, 2 a dark box."""
        return self.place(1714, "popup_chooser_panel_item", model, rect, {
            "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
            "label_style#6262": v("Byte", 0), "style#6266": v("Byte", style),
            "color#7528": v("Int16", 6)})

    def trigger(self, atom: dict, rect) -> dict:
        """A click target for a trigger atom. Place it BEFORE (under) its picture."""
        return self.place(1880, "trigger_panel_item", atom, rect,
                          {"title#6241": v("String", ""), "style#6694": v("Int32", 0)})

    def shown_when(self, item: dict, condition: str, initially: bool) -> None:
        """Show `item` only while `condition` holds, e.g. "MODE == 1" (a parameter's preset id)."""
        item["fields"]["is_visible#6309"] = v("Bool", initially)
        self.expressions.append({"Object": obj(1728, "panel_expression", {
            "expression#6274": v("String", condition),
            "attribute_id#6316": v("Int16", 6309), "panel_item#6275": refer(self.pending, item)})})
        for entry in self.record:
            if entry["item"] is item:
                entry["condition"] = condition

    def panel(self, main: dict, name: str = "Front") -> dict:
        """The finished panel, made from the device's Main panel."""
        front = copy.deepcopy(main)
        front["fields"]["root_item#6212"]["value"]["fields"]["items#6221"] = v("ObjectList", self.items)
        front["fields"].update({"name#6211": v("String", name), "width#6232": v("Byte", self.width),
                                "height#6233": v("Byte", self.height),
                                "expressions#6277": v("ObjectList", self.expressions)})
        return front


def pop_out_slot(body: dict, items: list, pending: list, front: dict) -> None:
    """The λ slot (17 x 17): the output arrows 2 x 2 and the ↗ button that opens `front` as a
    floating window. No Detail panel, so no expand arrow."""
    arrows = [entry for entry in items if entry["Object"]["class_id"] == 1717]
    for i, arrow in enumerate(arrows):
        arrow["Object"]["fields"]["layout_settings#6226"] = v("Object", m.layout((i % 2) * 9, (i // 2) * 6, 8, 5))
    opener = m.panel_item(1726, "popup_panel_button_panel_item", None, pending, {"title#6241": v("String", "")})
    opener["fields"]["layout_settings#6226"] = v("Object", m.layout(0, 12, 17, 5))
    opener["fields"]["panel_to_show#6270"] = v("Object", front)  # the opener, read first, owns it
    items[:] = [*arrows, {"Object": opener}]
    body["fields"]["panels#6213"]["value"].append(list_ref(pending, front))
