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
    ("frequency", "Frequency", "Freq", -48.0, 48.0, 0.0, 0),
    ("shape", "Shape", "Shape", 0.0, 1.0, 0.5, 1),
    ("slope", "Slope", "Slope", 0.0, 1.0, 0.5, 1),
    ("smoothness", "Smoothness", "Smooth", 0.0, 1.0, 0.5, 1),
    ("shift", "Shift", "Shift", 0.0, 1.0, 0.5, 1),
]
# Choices: Nitro input, parameter name, entries, default.
CHOICES = [
    ("range_mode", "Range", ("Low", "Medium"), 1),
    ("ramp_mode", "Ramp", ("AD", "Looping", "AR"), 1),
    ("output_mode", "Output", ("Gates", "Amplitude", "Slope", "Frequency"), 0),
    ("gate_source", "Gate", ("Off", "Notes"), 1),
]
# The core's inputs in declared order (ebb.nitro.in); "note" is the host's note input.
INPUTS = [k[0] for k in KNOBS] + [c[0] for c in CHOICES] + ["note"]

# Main panel, 17 x 17 (docs/ui/lambda-ebb.md rev 2): (x, y, w, h).
MAIN_LABELS = [("Range", (0, 0, 5, 1)), ("Output", (12, 0, 5, 1)), ("Ramp", (6, 2, 5, 1))]
MAIN_POPUPS = {"range_mode": (0, 1, 5, 2), "output_mode": (12, 1, 5, 2), "ramp_mode": (6, 4, 5, 2)}
MAIN_KNOBS = {"frequency": (1, 3, 5, 4), "shape": (11, 3, 5, 4), "slope": (0, 7, 5, 4),
              "smoothness": (6, 6, 5, 4), "shift": (12, 7, 5, 4)}
ARROWS = [(0, 11), (9, 11), (0, 14), (9, 14)]
# Detail panel, 35 x 53. Clock and Base (rows 1 to 4) come with the host-tempo clock.
DETAIL_LABELS = [("Gate", (1, 5, 10, 1)), ("Names", (1, 9, 10, 1))]
DETAIL_POPUPS = {"gate_source": (1, 6, 12, 2)}
NAME_FIELDS = [(1, 10, 10, 2), (12, 10, 10, 2), (1, 12, 10, 2), (12, 12, 10, 2)]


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

    for text, rect in MAIN_LABELS:
        label("Main", text, rect)
    for key, rect in MAIN_POPUPS.items():
        popup("Main", key, rect)
    titles = {k[0]: k[2] for k in KNOBS}
    for key, rect in MAIN_KNOBS.items():
        place("Main", 1687, "knob_panel_item", controls[key], rect, {
            "attribute_id#11012": v("Byte", 255), "title#6241": v("String", titles[key]),
            "knob_size#6223": v("Byte", 1), "knob_style#7055": v("Byte", 3),
            "label_color#7056": v("Int16", 6), "pie_color#7057": v("Int16", 6),
            "show_value_popup#10569": v("Bool", True), "show_value_popup_above#12359": v("Bool", False)})
    for i, (x, y) in enumerate(ARROWS):
        place("Main", 1717, "mapping_source_panel_item", sources[i], (x, y, 5, 3), {
            "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""),
            "filename#6258": v("String", "")})
        label("Main", str(i + 1), (x + 5, y, 3, 3))
    for text, rect in DETAIL_LABELS:
        label("Detail", text, rect)
    for key, rect in DETAIL_POPUPS.items():
        popup("Detail", key, rect)
    for i, rect in enumerate(NAME_FIELDS):
        place("Detail", 1762, "text_field_panel_item", names[i], rect, {
            "multiline#6402": v("Bool", False), "horizontal_alignment#6684": v("Byte", 0),
            "style#6685": v("Byte", 0)})

    panels = {"Main": (main, 17, 17), "Detail": (detail, 35, 53)}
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
    import hashlib
    for key, value in (("application_version_name", profile["version"]), ("device_name", project["name"]),
                       ("device_uuid", uid), ("device_id", f"modulator:{uid}"),
                       ("device_category", project["identity"]["category"]),
                       ("device_creator", project["identity"]["creator"]),
                       ("creator", project["identity"]["creator"]), ("device_description", description),
                       ("revision_id", hashlib.sha1(f"{uid}:1".encode()).hexdigest()), ("tags", keywords)):
        meta[key] = v("Uuid" if key == "device_uuid" else "String", value)
    m.resolve(body, pending)
    ids = {id(item): index for index, item in enumerate(m.walk(body), 1)}
    proxy_slot["ObjectRef"] = ids[id(note_proxy)]
    return document


if __name__ == "__main__":
    text = assemble.assemble(HERE.parent / "nitro" / "ebb.nitro.in")
    header = "// GENERATED by device/build.py from ../nitro/ebb.nitro.in and its parts. Do not edit.\n"
    (HERE / "ebb.nitro").write_text(header + text, encoding="utf-8", newline="\n")
    modulator_build.main(HERE, OUTPUTS, builder=build_ebb)
