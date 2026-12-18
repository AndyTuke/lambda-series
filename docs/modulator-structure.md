# Modulator document structure (clean-room notes)

Written by Roger, 2026-12-18. Target: Windows x64, Bitwig 6.1.10, Patchbay BML 0.36.0-dev.17.

Scope: what is known about the structure of a `.bwmodulator` (document type `application/bitwig-modulator`) from licensed or permitted sources only. No Bitwig install file, jar or factory modulator was opened; no tool that reads them was used; nothing was run or built.

## Sources and their standing

| Short name | Where | Standing |
|---|---|---|
| BP | `D:\Dev\bitwig-devices-blueprint` (clone of polarity/bitwig-devices-blueprint, local HEAD bdc5341). `scripts/*.py` and `docs/*.md` | Repo notes say Nitro AST tools MIT, codec and bridge GPL-3.0-only. Python scripts: no LICENSE file seen by Roger in this pass (not checked, treat as read-for-structure) |
| CODEC | `BP/tools/document_codec/src/names.rs` | GPL-3.0-only. Its header says the tables were extracted from a "Research" parser snapshot, so the class/field names originate from analysis of Bitwig; Roger quotes only numeric IDs and plain names, not the obfuscated names in its comments |
| PBD | polarity/bitwig-devices at 24efdf1: `devices/common/modulator.py`, `modulators/key-quantizer/*`, `modulators/gesture-loop/*`, `Bitwig-6.1.10/README.md` | No LICENSE file. Permission is by Polarity's reply relayed by Andy on 2026-12-18 ("public, anything can be used or copied"); not yet written in the repo. Treat as permitted, ask Polarity to add a LICENSE |
| PB | `D:\Patchbay\BML-0.36.0-dev.17-windows\docs\sdk\frameworks.md`, `mods\custom-device-registrar\README.md` | MIT |
| UG | https://www.bitwig.com/userguide/latest/modulator | Bitwig's public guide |

Polarity's code reads as a structural shell: its own header says "Only structural class and field contracts are represented here. No factory document, object payload, cipher key, or compiled host DSP is embedded" (PBD `devices/common/modulator.py` lines 1-7).

Status words: confirmed = read in a primary source, reported = a source claims it, untested = nobody has shown it on 6.1.10 Windows.

## What is known

### 1. Root object and what it must contain

- The body root is class 1735, named `modulator_contents` (PBD `modulator.py` line 206; CODEC `names.rs` line 64). The metadata block is class 4 `meta` with `type` = `application/bitwig-modulator`, `device_id` = `modulator:<uuid>`, `device_uuid`, `is_polyphonic` (PBD `modulator.py` lines 233-249). Confirmed (as built by Polarity; Key Quantizer revision 1 loaded for a user on 6.1.7 per its README, revision 3 not host tested; Gesture Loop rev 3 recall confirmed on Windows 6.1.7 per the downloads table in `Bitwig-6.1.10/README.md`). On 6.1.10 Windows: untested.
- Fields the shell sets on the root (PBD `modulator.py` lines 206-231): `child_components#173` (list of executable components), `panels#6213`, `proxy_in_ports#177` (six entries), `proxy_out_ports#178` (empty list), `settings#6194` NullObject, `device_UUID#6369`, `device_name#6370`, `description#6371`, `creator#6372`, `category#6375`, `keywords#6374`, `device_revision#13647`, `can_be_polyphonic#6707`, `should_be_polyphonic_by_default#6724`, `should_enable_perform_mode_by_default#6725`, `accent_color#9796`, `context_menu_panel#6834`, `inspector_panel#9820`, `detail_panel#6695` (both null in the shell), plus fft and sleep fields. Confirmed as what Polarity writes; which of them Bitwig strictly requires is unknown.
- Header: `format_version` 3, `serialization_format` 2, `document_version` 200 (PBD `modulator.py` lines 255-258). The blueprint lint caps a modulator at 202 and rejects higher on insert with InvalidDocumentVersionException (BP `scripts/document_lints.py` lines 14-25 and `lint_document_version`, lines 121-130). Observed on the 6.1.3 factory library per that comment; not re-measured on 6.1.10.
- Every executable component must be listed in the root `child_components` list. A component that is only serialized inside another component's field is parsed but never scheduled and stays dead with no error (BP `document_lints.py` `lint_scheduling`, lines 145-177; PBD `modulator.py` line 232 comment and Key Quantizer `build.py` lines 232-234 "owned and scheduled before its consumer"). Confirmed (rule is derived from a host failure, per the file's own docstring).
- Object references are 1-based positions in serialization order, resolved after the tree is final (BP `document_lints.py` `owned_objects`, lines 66-76; PBD `modulator.py` `walk`/`resolve`, lines 81-96).

### 2. How the modulation output is declared and wired

- The thing a mapping arrow drives is a "mapping source" component, class 1929 (unnamed in CODEC). In the shell it has `name#3639`, `preset_identifier#3640`, `port_color#10378`, `display_settings#5452` (a StringToObjectMap), `name_panel_value#6842` (ref to a string panel value), and component `settings#6194` (PBD `modulator.py` lines 110-118). Confirmed.
- Its value comes from its single inport connection: `inport_connections#614` in `settings#6194` holds one connection (class 105) whose `source_component#248` is the producing component and `outport_index#249` the port. In Gesture Loop the source is fed from output 0 of the Nitro core (PBD `gesture-loop/build.py` lines 580-583); in Key Quantizer from the Nitro core's output 0 (PBD `key-quantizer/build.py` line 114). Confirmed.
- So the chain is: controls and transport -> Nitro atom (class 1721) -> mapping source (1929) -> mapping panel item (1717). The Nitro output feeding the source is a plain audio-rate scalar output (`audio_outport f32 out;`, PBD `key_quantizer.nitro` line 35; Gesture Loop `gesture_loop.nitro` lines 87-88).
- Polyphony is per-component: `is_polyphonic#615` in the component settings and `can_be_polyphonic#6707` on the root. Key Quantizer sets the core, the source and the input knob polyphonic (PBD `key-quantizer/build.py` lines 89, 113-114, 229-231). Confirmed as constructed; per-voice behaviour is "not host tested" per its README line 125-127.
- The source is not named in the root's `proxy_out_ports` (that list is empty in the shell). Modulators therefore do not use an output proxy; the source atom plus its mapping panel item is the output (inference from PBD `modulator.py` line 212, 110-118; confirmed that Polarity builds it this way, no statement from Bitwig).

### 3. The mapping arrow panel item (class 1717)

- Class 1717 is `mapping_source_panel_item` (CODEC `names.rs` line 93). Built as a panel item whose `data_model#6220` is an ObjectRef to the mapping source (1929), with `attribute_id#11012` = 255, `title#6241` = "", `filename#6258` = "" (PBD `modulator.py` lines 149-152 and `panel_item` lines 50-63; Key Quantizer `build.py` lines 159-163). Confirmed.
- The binding is by reference: one 1717 item points at one 1929 source. The shell holds exactly one of each.
- Layout is a class 1694 `grid_panel_item_layout_settings` with `x#6215`, `y#6216`, `width#6217`, `height#6218` (PBD `modulator.py` lines 43-47). Key Quantizer places the arrow at x=12, y=0, 5 wide, 4 tall (`build.py` line 159).
- The rules in BP: the Main panel must exist and be named "Main"; width must equal 17 and height at most 17; every visible item must fit inside 17x17; a 1717 item must be at least 5 columns by 3 rows because the native arrow is fixed size and gets clipped (BP `document_lints.py` lines 26-30 constants, 305-353 `lint_modulator_panel`; PANEL016, PANEL017). Confirmed as lint rules; the 17x17 and 5x3 numbers come from host observation per the file comments, 6.1.3/6.1.7 era.
- Panel tree: panel (1680) -> `root_item#6212` grid_panel_item (1681) -> `items#6221` list of items (PBD `modulator.py` lines 177-201). Item classes seen: 1762 text field (name), 1702 toggle, 1687 knob, 1683 label, 1714 popup chooser (Key Quantizer `build.py` lines 155-208).
- A larger second panel can be reached via the root's `detail_panel#6695` reference to a panel named "Detail" (35x53 in Key Quantizer); this gives the expansion affordance (Key Quantizer README lines 23-28; `build.py` lines 167-169, 219-228). Confirmed by Polarity; host behaviour on 6.1.10 untested.

### 4. Several outputs and several arrows

- UG confirms that Bitwig's own modulators have many outputs, each with its own arrow: Macro-4 (4), Select-4 (4), Vector-4 (4), Vector-8 (8), XY (2), Buttons (2), Globals (3), Expressions (4), Channel-16 (16), Pitch-12 (12), ParSeq-8 (8), Voice Control (up to 16). The guide says nothing about how this is stored. https://www.bitwig.com/userguide/latest/modulator
- No licensed source shows a third-party document with more than one 1717 item. Neither Polarity modulator has more than one (PBD `modulator.py` line 183 items list; Key Quantizer `build.py` line 159). BP lints do not cap the count of 1717 items (`document_lints.py` lines 305-353 check only bounds and size).
- The structure suggests the obvious extension: N mapping sources (1929), each with its own one-connection inport from a distinct Nitro outport, each with its own 1717 item whose `data_model` points at it, all sources listed in `child_components`, and N names via `name_panel_value`. This is an inference from the single-output shape, not a documented or observed fact. Untested.
- Polarity's Nitro cores already have several outputs (Gesture Loop: `out`, `recording`, `saved[n]`, build.py lines 566-575) with `outport_index#249` choosing which one a consumer reads; this shows the connection mechanism can address non-zero outputs. The only consumer of the second output is a Nitro display state atom, not a mapping source.
- Unknown: whether Bitwig accepts two 1929 sources in one modulator, whether the `display_settings` map or `name_panel_value` must be unique, how Bitwig assigns the source identity that a saved mapping refers to (probably the `preset_identifier#3640` string; not shown), and how the Macro-4 style multi-source modulators store theirs.

### 5. Note input and host transport / beat position

- Transport: confirmed that a modulator document can contain a `transport_component` (class 1839, field `use_double_precision_beattime#10070`; CODEC `names.rs` lines 103, 770-771). Key Quantizer creates one, schedules it in `child_components`, and wires one Nitro input to its outport 15, which carries the host key-signature hash (Key Quantizer `build.py` lines 98-101, 111-113, 233; README line 45; `key_quantizer.nitro` imports `keysig` and declares `value_inport i32 ksig_hash`). The README line 45-48 states "transport output 15", decoded with `KeySignature.setFromHash`. Confirmed that transport outport 15 = key signature hash in Polarity's build (host-tested status: Key Quantizer rev 3 not host tested; rev 1 loaded).
- Beat position, tempo, play state: no licensed source lists the other transport outport indices. The `use_double_precision_beattime` field name suggests a beat-time output exists. Which index, and what type, is unknown. Not read from any Bitwig file.
- Gesture Loop's description says it loops "without transport sync" (`gesture-loop/build.py` line 26, DESCRIPTION). It is not an example of transport input.
- Notes: the shell declares six `proxy_in_ports` on the modulator root, in this order: audio port (class 242), two note ports (61), three ports of class 219 (PBD `modulator.py` lines 66-78, 202-205). Neither Polarity modulator wires any of them to a Nitro input; both modulators read only controls and, in Key Quantizer, the transport component. Whether these proxies deliver host note events or voice information is unknown. Untested.
- UG confirms the native modulators read notes and transport (Channel-16, Pitch-12, Expressions, Note Counter; Beat LFO, Steps in Transport mode, Sample and Hold Sync, Globals Play), so the host has such inputs available to its own modulators. https://www.bitwig.com/userguide/latest/modulator

### 6. Rules encoded in the blueprint scripts

| Rule | Where | Meaning |
|---|---|---|
| DOC003 | BP `document_lints.py` lines 14-25, 121-130 | modulator header version <= 202 |
| PANEL016 | lines 305-320 | modulator needs a panel named Main, 17 wide, at most 17 tall, items within 17x17 |
| PANEL017 | lines 328-335 | mapping item 1717 at least 5x3 |
| PANEL018/019 | lines 336-352 | icon over toggle and name field default length (<= 10 characters, one word): host-observed cosmetic limits |
| GRAPH003/008 | lines 145-177 | every component scheduled in root `child_components`, each with settings |
| PANEL020, PANEL021 | lines 355-391 | clickable stack needs a child; indexed atoms in panel expressions are read as plain integers |
| Surface selection | BP `modulator_preflight.py` lines 46-49 | `surface: "modulator"` selects this gate; needs `external-builder` adapter (lines 76-78), builds twice for determinism and roundtrips through the codec (later in `preflight()`) |
| Host evidence still needed | `modulator_preflight.py` lines 483-492 | "modulation output and mapping" is listed as host evidence the offline gate cannot give |
| Nitro lints | `modulator_preflight.py` lines 141-154 | audio-device source rules are advisory (warnings) for modulators: "a host-accepted modulator may differ" |
| Project contracts | BP `project_contracts.py` | manifest `bitwig-project.json` plus platform overlay (`extends`, `target`, `output`); overlay for 6.1.10 exists in the Blueprint Gain folder only |

`project_contracts.py` encodes no modulator structure, only manifest loading (lines 1-109).

### 7. Patchbay side

- Framework: Nitro Devices (`custom-device-registrar`) loads `.bwmodulator` files from folders listed under `directories.modulator`, reading each file's UUID; `registrations[].type` is `DEVICE`, `MODULATOR` or `MODULE` (PB `custom-device-registrar/README.md` lines 3, 27, 58, 71, 75; `docs/sdk/frameworks.md` lines 21, 288). Confirmed. These docs describe loading only, not structure.

## What is unknown (and not answerable from the licensed sources)

1. Whether two or more mapping sources and arrows in one modulator document are accepted and independently mappable.
2. How Bitwig identifies a mapping source in saved projects (which field), and whether it must be unique per modulator.
3. What the six root `proxy_in_ports` carry, and whether any gives note events.
4. Transport outport indices other than 15, in particular beat position, tempo and play state, and their value types.
5. Whether a document with more than one 1929 source fits the unlisted fields (`display_settings`, port colour).
6. Whether any of Polarity's modulators behaves correctly on Windows 6.1.10: its README says "Windows and Linux 6.1.10 were not tested" for them (`Bitwig-6.1.10/README.md` line 12, the last bullet of the Changes section; the sentence's exact scope is Gesture Loop rev 3, Key Quantizer and others have no confirmed macOS test; Windows and Linux 6.1.10 were not tested).
7. The meaning of the shell's 24x16 panel size vs the 17x17 rule: the shell uses 24x16 (`modulator.py` line 197) and Key Quantizer overrides to 17x17 (`build.py` line 220). Use 17x17 as the lint demands.

## Proposed minimal experiments (in order, cheapest first)

**Status 2026-12-18:** experiments 1 and 2 are done and pass on Bitwig 6.1.10 (Andy, via Patchbay): one output works, two outputs give two independent arrows with recall after a full restart, output -1 to +1 is bipolar. Experiments 4 and 5 are done (backlog #23): the transport (outports 0, 1, 2) and the note proxy both work in a modulator. Experiment 3 (more outputs) is done (backlog #24): 4, 5, 6 and 8 audio outputs from one core all load in a modulator on 6.1.10, despite Blueprint's NITRO014 warning.

Each is a build of our own document through the blueprint toolchain. All need Bitwig launched, so they wait for Andy's go-ahead.

1. **Single-output baseline.** Build a modulator from the Key Quantizer shape (shell, one Nitro core with one `audio_outport f32`, one 1929 source, one 1717 item, 17x17, no detail panel) with a trivial constant or ramp core. Insert in 6.1.10, map the arrow to a parameter, save, close Bitwig fully, reopen, and check the mapping and the value. Settles that our own document loads on 6.1.10 and recalls.
2. **Second arrow.** Copy the single-output document, add a second 1929 source with its own `preset_identifier#3640`, wired to Nitro output 1, plus a second 1717 item (5x3 or larger, non-overlapping) bound to it, both sources in `child_components`. Insert, map each arrow to a different parameter with a visibly different Nitro output (constant 0.25 and 0.75), save and recall. Pass = two arrows appear and drive independently after a cold restart. If only one works, record which field Bitwig keyed on (try distinct `name_panel_value` objects and distinct names next).
3. **Scale up.** If 2 passes, raise to four, then twelve outputs, within the 17x17 panel (the 5x3 minimum limits arrows per panel; ParSeq-8 style needs the Detail panel or a compact layout). Check performance and recall.
4. **Transport probe.** Copy Key Quantizer's transport wiring and connect a Nitro input to outport 15 (known), then probe other outport indices 0..14 one at a time with a Nitro core that writes the raw value to the modulation output, with tempo and play state changing. Mark any index that tracks beat position, tempo or play. Only our own document is read; nothing from Bitwig files.
5. **Note probe.** Wire one of the declared note proxy ports (class 61) to a Nitro `event_inport` of matching type and check whether note-on events reach the core while a note track plays. Do the same for the three class 219 ports and the audio proxy. Needs the Nitro event port type; Polarity's Gesture Loop shows an `event_inport void` form, not a note event type.
6. **Cold recall of an event/value path.** Reuse Gesture Loop's page approach only if state must persist; not needed for the first four.

## Open notes for Claude

- Nothing here required reading Bitwig files or `bitwig-nitro-tools`.
- `names.rs` provenance is the only grey point: its tables came from a "Research" parser snapshot. IDs and plain names above are only used because the brief allowed reading the codec source; they are not copied into our code.
- Polarity's permission is a relayed message, not a LICENSE file. Ask him to add a LICENSE file to the repo before we copy his shell code (as opposed to learning its structure).
