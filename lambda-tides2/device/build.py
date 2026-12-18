#!/usr/bin/env python3
"""Builds the λ Ebb modulator.

Assembles ebb.nitro from ../nitro/ebb.nitro.in and its parts, then makes the document: five
knobs, three mode popups and four output arrows on the Main panel (layout: docs/ui/lambda-ebb.md,
rev 2, symbols not yet included), and the gate source and output names on the Detail panel.
The choice atom, popup and Detail panel follow Polarity's public Key Quantizer build
(used with permission; see docs/nitro-notes.md).
"""
from __future__ import annotations

import copy
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parents[1] / "lambda-common"), str(HERE.parent / "tools")]
import modulator_build  # noqa: E402
import assemble  # noqa: E402

m, v, obj = modulator_build.m, modulator_build.v, modulator_build.obj
from devices.common.hybrid_controls import DecimalSpec, compiled_ports, configure_decimal, make_port  # noqa: E402
import compiler_profiles  # noqa: E402

OUTPUTS = 4

# Knobs: Nitro input, parameter name, title on the knob, min, max, default, unit (1 = percent).
KNOBS = [
    ("frequency", "Frequency", "Frequency", -48.0, 48.0, 0.0, 0),
    ("shape", "Shape", "Shape", 0.0, 1.0, 0.5, 1),
    ("slope", "Slope", "Slope", 0.0, 1.0, 0.5, 1),
    ("smoothness", "Smoothness", "Smooth", 0.0, 1.0, 0.5, 1),
    ("shift", "Shift", "Shift", 0.0, 1.0, 0.5, 1),
]
# Choices: Nitro input, parameter name, entries, default.
CHOICES = [
    ("range_mode", "Range", ("Low", "Medium"), 1),
    ("ramp_mode", "Ramp", ("AD", "Looping", "AR"), 1),
    ("output_mode", "Output", ("Gates", "Amplitude", "Slope/Phase", "Frequency"), 0),
    ("gate_source", "Gate", ("Off", "Notes"), 1),
]
# The core's inputs in declared order (ebb.nitro.in); "note" is the host's note input.
INPUTS = [k[0] for k in KNOBS] + [c[0] for c in CHOICES] + ["note"]

# The panels (docs/ui/lambda-ebb.md): (page, kind, what, (x, y, w, h)). Kinds: label (what =
# text), popup and knob (what = Nitro input), arrow and name (what = output 0 to 3).
# Main (17 x 17) is the collapsed slot in the device chain; Detail (35 x 53) the expanded panel.
PANEL_SIZES = {"Main": (17, 17), "Detail": (35, 53)}
LAYOUT = [
    # Main: the four arrows, numbered (rev 3 M1 to M8).
    ("Main", "label", "1", (0, 0, 8, 3)),
    ("Main", "label", "2", (9, 0, 8, 3)),
    ("Main", "arrow", 0, (0, 3, 8, 5)),
    ("Main", "arrow", 1, (9, 3, 8, 5)),
    ("Main", "label", "3", (0, 9, 8, 3)),
    ("Main", "label", "4", (9, 9, 8, 3)),
    ("Main", "arrow", 2, (0, 12, 8, 5)),
    ("Main", "arrow", 3, (9, 12, 8, 5)),
    # Detail: the front panel (rev 3 items 1 to 16, 21 to 25; reserved cells left empty).
    ("Detail", "label", "Range", (0, 0, 12, 3)),
    ("Detail", "label", "Output", (23, 0, 12, 3)),
    ("Detail", "popup", "range_mode", (0, 3, 12, 3)),
    ("Detail", "popup", "output_mode", (23, 3, 12, 3)),
    ("Detail", "knob", "frequency", (0, 6, 11, 9)),
    ("Detail", "label", "Ramp", (11, 6, 13, 3)),
    ("Detail", "popup", "ramp_mode", (11, 12, 13, 3)),
    ("Detail", "knob", "shape", (24, 6, 11, 9)),
    ("Detail", "knob", "smoothness", (13, 15, 9, 8)),
    ("Detail", "knob", "slope", (1, 17, 9, 8)),
    ("Detail", "knob", "shift", (25, 17, 9, 8)),
    ("Detail", "label", "Gate", (0, 26, 12, 3)),
    ("Detail", "popup", "gate_source", (0, 29, 12, 3)),
    ("Detail", "label", "Names", (0, 39, 12, 3)),
    ("Detail", "name", 0, (0, 42, 17, 3)),
    ("Detail", "name", 1, (18, 42, 17, 3)),
    ("Detail", "name", 2, (0, 45, 17, 3)),
    ("Detail", "name", 3, (18, 45, 17, 3)),
]


def choice(identifier: str, name: str, labels: tuple[str, ...], default: int) -> dict:
    return obj(180, "indexed_value_atom", {
        "settings#6194": v("Object", m.settings()),
        "channel_count#607": v("Byte", 0), "oversampling#608": v("Byte", 0),
        "preset_identifier#701": v("String", identifier),
        "name#374": v("String", name), "short_name#821": v("String", name),
        "should_inherit_name#10561": v("Bool", False),
        "value_type#702": v("Object", obj(155, "indexed_value_type", {
            "items#393": v("ObjectList", [{"Object": obj(258, "indexed_value_item", {
                "id#650": v("Byte", index), "name#651": v("String", label),
                "icon#9823": v("String", ""), "description#9824": v("String", ""),
                "deprecated#10795": v("Bool", False),
            })} for index, label in enumerate(labels)]),
            "default_value#6958": v("Byte", default), "is_periodic#16667": v("Bool", False),
        })),
        "allow_automation#7489": v("Bool", True),
        "allow_modulation#7490": v("Bool", False), "value#457": v("Byte", default),
    })


def build_ebb(project: dict, binary: bytes, profile: dict, outputs: int) -> dict:
    document = m.modulator_shell()
    body = document["body"]
    old = list(m.walk(body))
    main = next(item for item in old if item["class_id"] == 1680)
    detail = copy.deepcopy(main)
    shell_knob = next(item for item in old if item["class_id"] == 1763)
    templates = list(m.walk(m.component_templates()["body"]))
    core = copy.deepcopy(next(item for item in templates if item["class_id"] == 1721))
    port = next(item for item in templates if item["class_id"] == 2428)
    pending: list = []

    # The core.
    _, signature = compiled_ports(compiler_profiles.unpack_ast(binary, profile), native_note_abi=True)
    names_in = [entry["name#8557"] for entry in signature[True]]
    expected = INPUTS[:-1] + ["note_thru"]
    if names_in != expected or len(signature[False]) != OUTPUTS:
        raise ValueError(f"core ports {names_in} / {len(signature[False])} outputs, expected {expected} / {OUTPUTS}")
    core["fields"]["code_storage#10421"] = v("ByteArray", list(b"\0" + binary))
    for incoming, key in ((True, "nitro_inputs#15756"), (False, "nitro_outputs#15757")):
        core["fields"][key] = v("ObjectList", [make_port(port, entry) for entry in signature[incoming]])

    # Controls.
    controls: dict[str, dict] = {}
    knob_template = copy.deepcopy(shell_knob)
    knob_template["class_id"], knob_template["class_name"] = 289, "decimal_value_atom"
    for key in ("bipolar_panel_value#6411", "name_panel_value#6841", "associated_modulation_source#6846"):
        del knob_template["fields"][key]
    for port_name, name, title, low, high, default, unit in KNOBS:
        atom = configure_decimal(knob_template, DecimalSpec(name, port_name.upper(), low, high, default, 1))
        atom["fields"]["short_name#821"] = v("String", title)
        atom["fields"]["value_type#702"]["value"]["fields"]["unit#296"] = v("Byte", unit)
        controls[port_name] = atom
    for port_name, name, labels, default in CHOICES:
        controls[port_name] = choice(port_name.upper(), name, labels, default)

    # Wiring, in the core's input order; the note input owns the host's note proxy.
    proxy_slot = body["fields"]["proxy_in_ports#177"]["value"][1]
    note_proxy = proxy_slot["Object"]
    wires = []
    for name in INPUTS:
        if name == "note":
            wire = m.connection(note_proxy, [], 0)
            wire["Object"]["fields"]["source_component#248"] = v("Object", note_proxy)
            wires.append(wire)
            proxy_slot.clear()
            proxy_slot["ObjectRef"] = 0
        else:
            wires.append(m.connection(controls[name], pending))
    core["fields"]["settings#6194"]["value"] = m.settings(0, 0, wires)

    # Outputs: a name value and a mapping source each.
    names, sources = [], []
    for i in range(OUTPUTS):
        name_value, source = modulator_build.mapping_source(i + 1, f"Out{i + 1}")
        pending.append((source["fields"]["name_panel_value#6842"], name_value))
        source["fields"]["settings#6194"]["value"] = m.settings(0, 0, [m.connection(core, pending, i)])
        names.append(name_value)
        sources.append(source)

    # Panels.
    items: dict[str, list] = {"Main": [], "Detail": []}

    def place(page, cid, cname, model, rect, extras):
        item = m.panel_item(cid, cname, model, pending, extras)
        item["fields"]["layout_settings#6226"] = v("Object", m.layout(*rect))
        items[page].append({"Object": item})
        return item

    def label(page, text, rect):
        place(page, 1683, "label_panel_item", None, rect, {
            "text#6219": v("String", text), "color#6520": v("Byte", 6),
            "horizontal_alignment#6400": v("Byte", 0), "vertical_alignment#6401": v("Byte", 1),
            "font#7188": v("Byte", 0)})

    def popup(page, key, rect):
        place(page, 1714, "popup_chooser_panel_item", controls[key], rect, {
            "attribute_id#11012": v("Int16", 457), "title#6241": v("String", ""),
            "label_style#6262": v("Byte", 0), "style#6266": v("Byte", 7), "color#7528": v("Int16", 6)})

    titles = {k[0]: k[2] for k in KNOBS}
    for page, kind, what, rect in LAYOUT:
        width, height = PANEL_SIZES[page]
        if rect[0] + rect[2] > width or rect[1] + rect[3] > height:
            raise ValueError(f"{page} {kind} {what} {rect} is outside {width} x {height}")
        if kind == "label":
            label(page, what, rect)
        elif kind == "popup":
            popup(page, what, rect)
        elif kind == "knob":
            place(page, 1687, "knob_panel_item", controls[what], rect, {
                "attribute_id#11012": v("Byte", 255), "title#6241": v("String", titles[what]),
                "knob_size#6223": v("Byte", 1), "knob_style#7055": v("Byte", 3),
                "label_color#7056": v("Int16", 6), "pie_color#7057": v("Int16", 6),
                "show_value_popup#10569": v("Bool", True), "show_value_popup_above#12359": v("Bool", False)})
        elif kind == "arrow":
            place(page, 1717, "mapping_source_panel_item", sources[what], rect, {
                "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""),
                "filename#6258": v("String", "")})
        elif kind == "name":
            place(page, 1762, "text_field_panel_item", names[what], rect, {
                "multiline#6402": v("Bool", False), "horizontal_alignment#6684": v("Byte", 0),
                "style#6685": v("Byte", 0)})
        else:
            raise ValueError(f"unknown panel kind {kind!r}")

    panels = {page: (panel, *PANEL_SIZES[page]) for page, panel in (("Main", main), ("Detail", detail))}
    for page, (panel, width, height) in panels.items():
        panel["fields"]["root_item#6212"]["value"]["fields"]["items#6221"] = v("ObjectList", items[page])
        panel["fields"].update({"name#6211": v("String", page), "width#6232": v("Byte", width),
                                "height#6233": v("Byte", height), "expressions#6277": v("ObjectList", [])})
    body["fields"]["panels#6213"] = v("ObjectList", [{"Object": p[0]} for p in panels.values()])
    detail_ref = v("ObjectRef", 0)
    body["fields"]["detail_panel#6695"] = detail_ref
    pending.append((detail_ref, detail))

    # Every executable component is owned and scheduled before its consumer.
    children = [*names, *controls.values(), core, *sources]
    body["fields"]["child_components#173"] = v("ObjectList", [{"Object": c} for c in children])

    uid, description = project["identity"]["uuid"], project["presentation"]["description"]
    keywords = "function generator envelope lfo slope"
    for key, value in (("device_UUID#6369", uid), ("device_name#6370", project["name"]),
                       ("description#6371", description), ("creator#6372", project["identity"]["creator"]),
                       ("category#6375", project["identity"]["category"]), ("keywords#6374", keywords)):
        body["fields"][key] = v("Uuid" if key == "device_UUID#6369" else "String", value)
    meta = document["metadata"]["fields"]
    for key, value in (("application_version_name", profile["version"]), ("device_name", project["name"]),
                       ("device_uuid", uid), ("device_id", f"modulator:{uid}"),
                       ("device_category", project["identity"]["category"]),
                       ("device_creator", project["identity"]["creator"]),
                       ("creator", project["identity"]["creator"]), ("device_description", description),
                       ("revision_id", modulator_build.revision_id(uid, binary)), ("tags", keywords)):
        meta[key] = v("Uuid" if key == "device_uuid" else "String", value)
    m.resolve(body, pending)
    ids = {id(item): index for index, item in enumerate(m.walk(body), 1)}
    proxy_slot["ObjectRef"] = ids[id(note_proxy)]
    modulator_build.check_read_order(body)
    return document


if __name__ == "__main__":
    text = assemble.assemble(HERE.parent / "nitro" / "ebb.nitro.in")
    header = "// GENERATED by device/build.py from ../nitro/ebb.nitro.in and its parts. Do not edit.\n"
    (HERE / "ebb.nitro").write_text(header + text, encoding="utf-8", newline="\n")
    modulator_build.main(HERE, OUTPUTS, builder=build_ebb)
