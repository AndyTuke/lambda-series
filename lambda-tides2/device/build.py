#!/usr/bin/env python3
"""Builds the λ Ebb modulator (rev 5).

Assembles ebb.nitro from ../nitro/ebb.nitro.in and its parts, then makes the document:
- the slot (17 x 17): the four output arrows and the ↗ button that opens the window;
- the window: the front panel from Victor's layout.json (docs/ui/lambda-ebb.md), drawn with
  lambda-core's panel helpers: knobs, mode steppers with LEDs lit in the hardware's colour code,
  the panel symbols (../symbols, CC-BY-SA), printed legends, the curve display (curve.sksl) and
  the output lights (lights.sksl).
The choice atom follows Polarity's public Key Quantizer build (used with permission; see
docs/nitro-notes.md).
"""
from __future__ import annotations

import copy
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parents[1] / "lambda-core" / "builder"), str(HERE)]
import modulator_build  # noqa: E402
import assemble  # noqa: E402
import layout  # noqa: E402
import panel  # noqa: E402
import check_layout  # noqa: E402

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

# The window's layout is Victor's (layout.json, docs/ui/lambda-ebb.md rev 5); check_layout.py
# and the build refuse it if any two items overlap, anything leaves the window or text cannot fit.
LAYOUT_FILE = HERE / "layout.json"
SYMBOLS = HERE.parent / "symbols"
# The hardware's colour code for the first, second and third setting (the printed discs).
GREEN, AMBER, MAGENTA = "#00F099", "#EBA100", "#E61980"
LED_COLOURS = {"range_mode": {0: GREEN, 1: AMBER}, "ramp_mode": {0: GREEN, 1: AMBER, 2: MAGENTA},
               "output_mode": {1: GREEN, 2: AMBER, 3: MAGENTA}}   # Gates: unlit, as on the hardware
DISPLAY_OUTPUTS = 3   # curve_shape, curve_state, lights (ebb.nitro.in)
LAST_BUILD: dict = {}  # the last window built, for preview.py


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
    shell_knob = next(item for item in old if item["class_id"] == 1763)
    templates = list(m.walk(m.component_templates()["body"]))
    core = copy.deepcopy(next(item for item in templates if item["class_id"] == 1721))
    port = next(item for item in templates if item["class_id"] == 2428)
    pending: list = []

    # The core.
    _, signature = compiled_ports(compiler_profiles.unpack_ast(binary, profile), native_note_abi=True)
    names_in = [entry["name#8557"] for entry in signature[True]]
    expected = INPUTS[:-1] + ["note_thru"]
    if names_in != expected or len(signature[False]) != OUTPUTS + DISPLAY_OUTPUTS:
        raise ValueError(f"core ports {names_in} / {len(signature[False])} outputs, "
                         f"expected {expected} / {OUTPUTS + DISPLAY_OUTPUTS}")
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

    # The window (rev 5): the plate, then Victor's items in his order. Drawings are owned after
    # the core, their source.
    data = layout.load(LAYOUT_FILE)
    problems = layout.check(data, check_layout.LONGEST)
    if problems:
        raise ValueError("layout.json: " + "; ".join(problems))
    drawings: list = []
    window = panel.Window(body, pending, *data["window"], children=drawings)
    window.plate(core, 4)
    for item in data["items"]:
        kind, rect = item["kind"], item["rect"]
        if kind == "knob":
            window.knob(controls[item["param"]], rect)
        elif kind == "stepper":
            window.popup(controls[item["param"]], rect, style=6)
        elif kind == "popup":
            window.popup(controls[item["param"]], rect, style=7)
        elif kind == "led":
            window.led(controls[item["param"]], rect, LED_COLOURS[item["param"]])
        elif kind == "symbol":
            window.symbol(SYMBOLS / f"{item['file']}.svg", rect, {"#4d4d4d": panel.DIM})
        elif kind == "text":
            window.text(rect, item["text"], item.get("colour", panel.LEGEND), item["size_px"], item.get("align", "middle"))
        elif kind == "display":
            window.drawing((HERE / "curve.sksl").read_text(encoding="utf-8"), core, OUTPUTS, rect, second=OUTPUTS + 1)
        elif kind == "lights":
            window.drawing((HERE / "lights.sksl").read_text(encoding="utf-8"), core, OUTPUTS + 2, rect)
        elif kind == "name":
            window.place(1762, "text_field_panel_item", names[item["output"] - 1], rect, {
                "multiline#6402": v("Bool", False), "horizontal_alignment#6684": v("Byte", 0),
                "style#6685": v("Byte", 0)})
        else:
            raise ValueError(f"layout.json: unknown kind {kind!r}")
    front = window.panel(main)
    LAST_BUILD.update(window=window, controls=controls)

    # The slot (17 x 17): the four arrows and the button that opens the window. No Detail panel,
    # so no expand arrow.
    slot = []
    for i in range(OUTPUTS):
        arrow = m.panel_item(1717, "mapping_source_panel_item", sources[i], pending, {
            "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""), "filename#6258": v("String", "")})
        arrow["fields"]["layout_settings#6226"] = v("Object", m.layout(0, 0, 8, 5))
        slot.append({"Object": arrow})
    body["fields"]["panels#6213"] = v("ObjectList", [{"Object": main}])
    panel.pop_out_slot(body, slot, pending, front)
    main["fields"]["root_item#6212"]["value"]["fields"]["items#6221"] = v("ObjectList", slot)
    main["fields"].update({"name#6211": v("String", "Main"), "width#6232": v("Byte", 17),
                           "height#6233": v("Byte", 17), "expressions#6277": v("ObjectList", [])})

    # Every executable component is owned and scheduled before its consumer.
    children = [*names, *controls.values(), core, *sources, *(entry["Object"] for entry in drawings)]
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
