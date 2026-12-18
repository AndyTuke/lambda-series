"""Builds a Bitwig modulator document with several outputs from one Nitro core.

Each output is its own mapping source (class 1929) fed from its own Nitro output,
with its own mapping arrow on the Main panel. The document shell comes from
modulator.py (Polarity, see its header); the compiler, codec and manifest helpers
come from the Device Blueprints clone (path in LAMBDA_BLUEPRINT).
"""
from __future__ import annotations

import argparse
import copy
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

BLUEPRINT = Path(os.environ.get("LAMBDA_BLUEPRINT", r"D:\Dev\bitwig-devices-blueprint"))
sys.path[:0] = [str(BLUEPRINT), str(BLUEPRINT / "scripts"), str(Path(__file__).resolve().parent)]

import compiler_profiles  # noqa: E402  (Blueprint scripts)
import project_contracts  # noqa: E402
import modulator as m  # noqa: E402  (our copy of Polarity's shell)
from devices.common.hybrid_controls import compiled_ports, make_port  # noqa: E402

v, obj = m.v, m.obj
ROW_HEIGHT = 4  # grid rows per output; the mapping arrow needs at least 5 x 3


def mapping_source(index: int, label: str) -> tuple[dict, dict]:
    """One output's string value (its name) and mapping source."""
    name_value = obj(1754, "string_panel_value", {
        "settings#6194": v("Object", m.settings()),
        "preset_identifier#6387": v("String", f"OUT{index}_LABEL"),
        "value#6391": v("String", label),
    })
    source = obj(1929, "", {
        "settings#6194": v("Object", m.settings()),
        "channel_count#607": v("Byte", 0), "oversampling#608": v("Byte", 0),
        "port_color#10378": v("Int16", 6),
        "name#3639": v("String", label),
        "preset_identifier#3640": v("String", f"OUT{index}_SOURCE"),
        "display_settings#5452": v("StringToObjectMap", []),
        "name_panel_value#6842": v("ObjectRef", 0),
    })
    return name_value, source


KNOB = ("knob",)


def build_document(project: dict, binary: bytes, profile: dict, outputs: int,
                   labels: list[str] | None = None, wiring: list[tuple] | None = None,
                   native: bool = False, compact: bool = False,
                   row_height: int = ROW_HEIGHT, extend=None, extra_outputs: int = 0) -> dict:
    """`wiring` has one entry per Nitro input, in declared order: KNOB (the Offset
    knob), ("transport", outport) or ("note",). Default: one Offset knob.
    `native` selects the host's native ABI for double and note-event ports.
    `compact` drops the name fields and packs the arrows 3 across (up to 15)."""
    wiring = wiring or [KNOB]
    labels = labels or [f"Out{i + 1}" for i in range(outputs)]
    has_knob = KNOB in wiring
    document = m.modulator_shell()
    body = document["body"]
    main = next(item for item in m.walk(body) if item["class_id"] == 1680)
    templates = list(m.walk(m.component_templates()["body"]))
    core = copy.deepcopy(next(item for item in templates if item["class_id"] == 1721))
    port = next(item for item in templates if item["class_id"] == 2428)
    pending: list = []

    # The Nitro core: its compiled outputs become the core's output ports.
    _, signature = compiled_ports(compiler_profiles.unpack_ast(binary, profile), native_note_abi=native)
    # extra_outputs: core outputs after the arrows' ones that feed something else (a drawing).
    if len(signature[False]) != outputs + extra_outputs or len(signature[True]) != len(wiring):
        raise ValueError(f"core must have {outputs + extra_outputs} outputs and {len(wiring)} inputs, found "
                         f"{len(signature[False])} outputs and {len(signature[True])} inputs")
    core["fields"]["code_storage#10421"] = v("ByteArray", list(b"\0" + binary))
    for incoming, key in ((True, "nitro_inputs#15756"), (False, "nitro_outputs#15757")):
        core["fields"][key] = v("ObjectList", [make_port(port, entry) for entry in signature[incoming]])

    # The Offset knob: a plain signed decimal (-100% to +100%) wired to the core's input,
    # which also gives the live compiler a connected seed (see probe.nitro).
    shell_knob = next(item for item in m.walk(body) if item["class_id"] == 1763)
    control = copy.deepcopy(shell_knob)  # only used when the wiring asks for the knob
    control["class_id"], control["class_name"] = 289, "decimal_value_atom"
    cf = control["fields"]
    for key in ("bipolar_panel_value#6411", "name_panel_value#6841", "associated_modulation_source#6846"):
        del cf[key]
    cf.update({"preset_identifier#701": v("String", "OFFSET"),
               "name#374": v("String", "Offset"), "short_name#821": v("String", "Offset")})
    cf["value_type#702"]["value"]["fields"].update({
        "min#292": v("Double", -1.0), "max#293": v("Double", 1.0),
        "value_origin#3014": v("Byte", 2), "unit#296": v("Byte", 1)})
    # Host inputs: the transport component, and the note proxy (the host's first note input).
    transport = obj(1839, "transport_component", {
        "settings#6194": v("Object", m.settings()),
        "use_double_precision_beattime#10070": v("Bool", True)})
    proxy_slot = body["fields"]["proxy_in_ports#177"]["value"][1]
    note_proxy = proxy_slot["Object"]
    wires = []
    for spec in wiring:
        if spec == KNOB:
            wires.append(m.connection(control, pending))
        elif spec[0] == "transport":
            wires.append(m.connection(transport, pending, spec[1]))
        elif spec[0] == "note":
            # The wire owns the proxy; the root slot then only references it.
            wire = m.connection(note_proxy, [], 0)
            wire["Object"]["fields"]["source_component#248"] = v("Object", note_proxy)
            wires.append(wire)
            proxy_slot.clear()
            proxy_slot["ObjectRef"] = 0
        else:
            raise ValueError(f"unknown wiring {spec!r}")
    core["fields"]["settings#6194"]["value"] = m.settings(0, 0, wires)

    # One source and one name value per output; source i reads Nitro output i.
    names, sources, items = [], [], []
    for i in range(outputs):
        name_value, source = mapping_source(i + 1, labels[i])
        pending.append((source["fields"]["name_panel_value#6842"], name_value))
        source["fields"]["settings#6194"]["value"] = m.settings(0, 0, [m.connection(core, pending, i)])
        names.append(name_value)
        sources.append(source)
        y = i * row_height
        if compact:
            arrow = m.panel_item(1717, "mapping_source_panel_item", source, pending, {
                "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""),
                "filename#6258": v("String", "")})
            arrow["fields"]["layout_settings#6226"] = v("Object", m.layout((i % 3) * 6, (i // 3) * 3, 5, 3))
            items.append({"Object": arrow})
            continue
        text = m.panel_item(1762, "text_field_panel_item", name_value, pending, {
            "multiline#6402": v("Bool", False), "horizontal_alignment#6684": v("Byte", 0),
            "style#6685": v("Byte", 0)})
        text["fields"]["layout_settings#6226"] = v("Object", m.layout(0, y, 12, row_height))
        arrow = m.panel_item(1717, "mapping_source_panel_item", source, pending, {
            "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""),
            "filename#6258": v("String", "")})
        arrow["fields"]["layout_settings#6226"] = v("Object", m.layout(12, y, 5, row_height))
        items += [{"Object": text}, {"Object": arrow}]

    # Offset label and knob under the arrows (only when wired).
    y = outputs * row_height
    if has_knob and compact:
        raise ValueError("compact layout has no room for the Offset knob")
    if has_knob:
        label = m.panel_item(1683, "label_panel_item", None, pending, {
            "text#6219": v("String", "Offset"), "color#6520": v("Byte", 6),
            "horizontal_alignment#6400": v("Byte", 0), "vertical_alignment#6401": v("Byte", 1),
            "font#7188": v("Byte", 0)})
        label["fields"]["layout_settings#6226"] = v("Object", m.layout(3, y, 11, 3))
        knob = m.panel_item(1687, "knob_panel_item", control, pending, {
            "attribute_id#11012": v("Byte", 255), "title#6241": v("String", ""),
            "knob_size#6223": v("Byte", 1), "knob_style#7055": v("Byte", 3),
            "label_color#7056": v("Int16", 6), "pie_color#7057": v("Int16", 6),
            "show_value_popup#10569": v("Bool", True), "show_value_popup_above#12359": v("Bool", False)})
        knob["fields"]["layout_settings#6226"] = v("Object", m.layout(4, y + 3, 9, min(8, 17 - (y + 3))))
        items += [{"Object": label}, {"Object": knob}]

    main["fields"]["root_item#6212"]["value"]["fields"]["items#6221"] = v("ObjectList", items)
    main["fields"].update({"name#6211": v("String", "Main"), "width#6232": v("Byte", 17),
                           "height#6233": v("Byte", 17), "expressions#6277": v("ObjectList", [])})
    body["fields"]["panels#6213"] = v("ObjectList", [{"Object": main}])
    # Every executable component is owned and scheduled before its consumer.
    uses_transport = any(w[0] == "transport" for w in wiring)
    children = [*names, *([control] if has_knob else []), *([transport] if uses_transport else []), core, *sources]
    body["fields"]["child_components#173"] = v("ObjectList", [{"Object": c} for c in children])

    uid, description = project["identity"]["uuid"], project["presentation"]["description"]
    for key, value in (("device_UUID#6369", uid), ("device_name#6370", project["name"]),
                       ("description#6371", description), ("creator#6372", project["identity"]["creator"]),
                       ("category#6375", project["identity"]["category"]), ("keywords#6374", "probe")):
        body["fields"][key] = v("Uuid" if key == "device_UUID#6369" else "String", value)
    meta = document["metadata"]["fields"]
    for key, value in (("application_version_name", profile["version"]), ("device_name", project["name"]),
                       ("device_uuid", uid), ("device_id", f"modulator:{uid}"),
                       ("device_category", project["identity"]["category"]),
                       ("device_creator", project["identity"]["creator"]),
                       ("creator", project["identity"]["creator"]), ("device_description", description),
                       ("revision_id", revision_id(uid, binary)), ("tags", "probe")):
        meta[key] = v("Uuid" if key == "device_uuid" else "String", value)
    if extend:
        # A probe adds panel items or panels here, before the references are numbered.
        extend(body=body, main=main, items=items, pending=pending, control=control, core=core,
               profile=profile, port=port)
    m.resolve(body, pending)
    if proxy_slot.get("ObjectRef") == 0:
        ids = {id(item): index for index, item in enumerate(m.walk(body), 1)}
        proxy_slot["ObjectRef"] = ids[id(note_proxy)]
    check_read_order(body)
    return document


def revision_id(uid: str, binary: bytes) -> str:
    """Changes whenever the compiled core changes. A fixed id (as Blueprint Gain uses) is
    untested with changed DSP: if Bitwig caches its optimised code by revision, a rebuilt
    device could keep running the old code."""
    return hashlib.sha1(f"{uid}:{hashlib.sha256(binary).hexdigest()}".encode()).hexdigest()


def check_read_order(body: dict) -> None:
    """Bitwig only resolves a reference to an object it has already read ("Index N out
    of bounds for length M" on load), so refuse any reference that points forward."""
    count, forward = 0, []

    def visit(item: dict, path: str) -> None:
        nonlocal count
        count += 1
        for key, field in item.get("fields", {}).items():
            if field["type"] == "ObjectRef" and field["value"] > count:
                forward.append(f"{path}/{key} -> {field['value']} (read {count})")
            elif field["type"] == "Object":
                visit(field["value"], f"{path}/{key}")
            elif field["type"] == "ObjectList":
                for entry in field["value"]:
                    if "Object" in entry:
                        visit(entry["Object"], f"{path}/{key}")
                    elif entry.get("ObjectRef", 0) > count:
                        forward.append(f"{path}/{key}[] -> {entry['ObjectRef']} (read {count})")

    visit(body, "")
    if forward:
        raise ValueError("forward references Bitwig cannot load: " + "; ".join(forward))


def build(workspace: Path, outputs: int, output: Path, inputs: Path, builder=None, **host) -> dict:
    """`builder(project, binary, profile, outputs, **host)` makes the document; default
    build_document. A device with its own panel passes its own."""
    builder = builder or build_document
    project = project_contracts.load(workspace / "bitwig-project.json")
    config, profile = compiler_profiles.validate_inputs(inputs)
    compiler_profiles.require_target(profile, project["target"])
    parser, _ = compiler_profiles.document_parser(config, profile)
    output.parent.mkdir(parents=True, exist_ok=True)
    source_file = workspace / project["sources"]["nitro"][0]
    with tempfile.TemporaryDirectory(prefix="lambda-mod-", dir=output.parent) as temporary:
        stage = Path(temporary)
        ast = stage / "core.nitrobin"
        compiler_profiles.compile_source(source_file, ast, inputs)
        document = builder(project, ast.read_bytes(), profile, outputs, **host)
        (stage / "document.json").write_text(json.dumps(document, indent=2) + "\n", encoding="utf-8")
        artifact = stage / output.name
        for step in (["from-json", str(stage / "document.json"), str(artifact)], ["roundtrip", str(artifact)]):
            result = subprocess.run([str(parser), *step], capture_output=True, text=True)
            if result.returncode != 0:  # show the codec's own message, not just the exit code
                raise RuntimeError(f"codec {step[0]} failed: {(result.stderr or result.stdout).strip()}")
        digest = hashlib.sha256(artifact.read_bytes()).hexdigest()
        os.replace(artifact, output)
    return {"output": str(output), "outputSha256": digest, "profileId": config["profileId"],
            "hostVerified": False}


def main(workspace: Path, outputs: int, builder=None, **host) -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=Path)
    parser.add_argument("--compiler-inputs", type=Path)
    parser.add_argument("--project-file", type=Path)
    args = parser.parse_args()
    project = project_contracts.load(args.project_file or workspace / "bitwig-project.json")
    output = args.output or workspace / project["output"]["path"]
    # The modulator gate does not pass compiler inputs, so default to the local
    # host tools built for the manifest's exact Bitwig version and platform.
    target = project["target"]
    inputs = args.compiler_inputs or (BLUEPRINT / "local/host-tools" /
        f"{target['platform']}-bitwig-{target['bitwigVersion']}" / "compiler-inputs.json")
    print(json.dumps(build(workspace, outputs, output.resolve(), inputs.resolve(), builder, **host)))
