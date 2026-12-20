# Nitro and Patchbay notes

Research findings from 2026-12-18, for building λ-series devices. Check versions again before relying on them; everything here is pre-release and moves fast.

## Andy's setup

- Windows x64, Bitwig Studio **6.1.10**. Claude Code in VS Code on the same PC.
- Patchbay Mod Loader `BML-0.36.0-dev.17-windows` unzipped at `D:\Patchbay\BML-0.36.0-dev.17-windows` (`bml-ui.cmd` starts it). Run through `bml-ui.cmd`.
- Map pack `patchbay-map-windows-6.1.10-2.0.0-dev.15.zip` installed by unzipping into `maps\` (the layout in Patchbay's `docs\maps.md`); the Maps page reports Bitwig 6.1.10 as supported (2026-12-18).
- Toolchain and the 6.1.10 profile patch: [tools/nitro/README.md](../tools/nitro/README.md). The blueprint demo built and loaded in Bitwig 6.1.10 on 2026-12-18.

## Patchbay (github.com/shaboogen-dev/Patchbay)

- By shaboogen, MIT, pre-release for testers, not affiliated with Bitwig. Patches Bitwig in memory at launch; Bitwig's files on disk are untouched. Bitwig must be started from the Patchbay window for mods to load.
- The 0.36.0-dev.17 release supports Bitwig up to 6.1.7. **6.1.10 needs the separate map pack** from the "Maps" release (tested on Windows 11 there; Linux and macOS offline only).
- Ten frameworks, all by shaboogen. We use **Framework: Nitro Devices** (mod ID `custom-device-registrar`, called Custom Nitro Registration in older releases). It registers every `.bwdevice`, `.bwmodulator` and `.bwmodule` in the folders listed under **Tools -> Device Folders**; they then appear in Bitwig's browser like native devices. Two files with the same UUID: first wins; a UUID Bitwig already has is not registered.

## Toolchain: Polarity's Device Blueprints (github.com/polarity/bitwig-devices-blueprint)

- Our base. Licensed: Nitro AST tools MIT; document codec and Nitro bridge **GPL-3.0-only** (fine with our AGPLv3; keep their notices if copied in).
- Three parts per device: DSP in a `.nitro` file, panel as an SkSL shader, parameters and wiring in a Python document builder. The build compiles with the Nitro compiler from Andy's own Bitwig install (no keys or donor devices).
- Needs Python 3.12 x64, Rust 1.85+ (edition 2024), a JDK 17+ with `javac`.
- Build targets shipped: Windows x64 6.1.3 and 6.1.7, Linux x64 6.1.7. **No 6.1.10 profile yet**: adding a Windows 6.1.10 compiler profile (JAR hashes for `bin\bitwig.jar` and `bin\libs.jar`) is part of backlog #18.
- Bitwig 6.1.7 and later require compressed Nitro code in device files.
- The 6.1.3 semantic compiler also needs `Library\nitro-std` and `Library\nitro-image` beside `bin`; check whether 6.1.10 needs the same.
- Modulators: use `scripts/modulator_preflight.py`; the main slot is 17 x 17 grid units with the mapping button; test the actual mapping in Bitwig.
- Known traps (AUTHORING.md): Nitro `mix()` and `clamp()`; read a port once into a local and fan it out; at most 30 audio inports and 3 audio outports per core; feed a drawing a four-lane `f32<4>` output, never a scalar; saved values can come back as defaults after a cold restart, so test recall after a full restart; keep one Nitro core where possible.
- AGENTS.md is written for coding agents: give each new device a fresh UUID and name; keep Nitro declarations, graph connections, panel bindings and the manifest's preflight contract in sync; run preflight after each change.

## Polarity's devices (github.com/polarity/bitwig-devices)

**No licence: read it for ideas, do not copy code** until Polarity adds a licence or gives permission (Andy has asked him; reply pending).

- **Key Quantizer** (modulator): the model for our modulators. Compact 17 x 17 slot (name, Input knob, mapping arrow) plus a separate native **Detail** panel (35 x 53) for the full controls, opened through the root's `detail_panel` reference. POLY (per-voice) on by default.
- **Gesture Loop** (modulator): persistent state in native `data_array_component` pages; cold-recall testing approach in `docs/COLD-RECALL-TESTING.md`.
- **Step Sequencer**: host clock from `value_inport bool transport_playing`, `audio_inport f64 beat_time` and `audio_inport f32 beats_per_frame`. This is what our Host tempo clock source needs.
- **Chord Arp**: note input via `event_inport NoteEvent` (`NOTE_ON`, `NOTE_OFF`, `key`, `v`). This is what our Notes clock source needs.
- Release tooling worth copying in spirit: offline device matrix, cold-recall preflight, distribution catalog check, Patchbay Launcher packaging, controlled host test procedure (`docs/BITWIG-TESTING.md`).
- His 6.1.10 builds were made and tested on Apple Silicon; Windows 6.1.10 untested. He built macOS variants on Windows by running the macOS compiler JARs under Windows Java.

## Open questions

- **Multiple outputs (Roger, 2026-12-18).** Bitwig's own modulators have several outputs, each with its own mapping button (Macro-4: 4, ParSeq-8: 8, Pitch-12: 12), so the host supports it. The blueprint's preflight sets no limit on mapping items (inference, untested), and no one had shown a Nitro modulator with more than one. A second output's source must be registered in the root child list or it is never scheduled. Tests, in order: (1) a Grid device with two Modulator Out modules, to see whether two arrows appear; (2) copy a blueprint modulator, add a second mapping item bound to a second output, map both, and check save and reload. A selector with one arrow is the known-good fallback. Earlier note: every modulator seen so far has one mapping arrow. Tides 2 has 4 outputs, Marbles 7, Stages 6. Prototype this first in #19 (options: one modulator per output, a channel select, or several outputs if Nitro allows). Asked Polarity. **Result (Andy, 2026-12-18, Bitwig 6.1.10 via Patchbay):** our own two-output modulator (lambda-probe/two) shows two mapping arrows, each maps to its own parameter, Out2 moves opposite to Out1, and both mappings survive save, full close and reopen. Output is bipolar: a Nitro output of -1 to +1 moves the target down and up from its own base value, 0 = no change, scaled by the arrow amount, clamped at the parameter ends. More than two outputs are untested.
- **Constant tables in a core (Andy, 2026-12-18, Bitwig 6.1.10 via Patchbay).** Nitro takes a constant table as `f32[N] tab = [1.0, 2.0, ...];` (square brackets; `{...}`, `const` and similar forms fail to compile). The compiler takes 64,000 values in about a second. Probes with 8,000 and 64,000 values (two tables each) loaded in a modulator, and their integer-table hash check passed (the Hash and Done arrows went full). Bitwig shows an "Optimising Devices" pop-up the first time it meets a large device: about 30 seconds for 64,000 values, a few seconds for 16,000; adding the same device again in the same session was almost instant. After saving a track with the 64,000-value probe in a Tool device, fully closing and reopening, Hash was full on load, so the tables survive recall. The pop-up did not return after closing and reopening a saved project, so the optimised result appears to be kept between sessions: the wait is a one-off per device build (a rebuilt device is a different file, and untested). Not yet known: the time for the 4,000-value build. The gate warns NITRO007 for state arrays (recall initialisation order); the recall test passed anyway. Tides 2 needs about 15,000 table values, so tables are not a blocker.
- **A modulator core's `process` runs once per audio frame (Andy, 2026-12-18, Bitwig 6.1.10 via Patchbay).** Probe Rate (lambda-probe/rate) works out the audio frames between calls as the move in beat position divided by `beats_per_frame`, and shows `frames / (frames + 64)` on an arrow. With the transport playing and Tool's Width at 0, a reference output of 0.5 read 50% and that arrow read 1.54%, which is 1/65, so one frame per call. This is the same rate as an audio device, not a block rate, so a port can step its ramp and slope one sample at a time as the upstream code does, and the cost is per frame. Earlier readings of arrow colour (first arrow white) were not a reliable indicator of value; read numbers instead. Scale: at 100% depth on a base of 0, an output of 1.0 reads 100% on Width.
- **A Nitro modulator's own knobs can be modulated by another modulator (Andy, 2026-12-18, Bitwig 6.1.10 via Patchbay).** An LFO added to the same device could be mapped onto the Offset knob of Probe Two Out, and the probe's outputs followed it. So a hardware CV jack with its attenuverter needs no panel item: the knob takes a mapping arrow, and the arrow's depth (negative allowed) is the attenuverter.
- **Four or more audio outputs in one core (Andy, 2026-12-18, Bitwig 6.1.10 via Patchbay).** Blueprint's preflight rule NITRO014 blocks four or more audio outputs per core on the Windows 6.1 profile, citing a JIT wrapper fault; its AUTHORING.md says three. For modulators the gate only warns. Our probes with 4, 5, 6 and 8 audio outputs from one core all loaded in a modulator on 6.1.10 with no crash, and the arrows showed as modulating, each at its own speed (judged from the arrow colour changes). So the rule is over-cautious here: Tides 2 (4 outputs), Stages (6) and Marbles (7) can each be one core. Arrow 8 of the 8-output probe was mapped to a parameter and modulated it. Saved and reopened with them in the project: still worked (Andy, 2026-12-18). Audio devices were not tested, and the rule may still hold there. The 3-output advice stays in AUTHORING.md for Polarity's device builds; our modulators ignore it.
- **Answered:** whether a modulator can receive notes and the beat position the way Note FX devices do. **Host inputs (Andy, 2026-12-18, Bitwig 6.1.10 via Patchbay):** a modulator can read the host transport and notes. Transport component (class 1839, double-precision beat time on) outports 0 = `transport_playing` (value bool), 1 = `beat_time` (audio f64), 2 = `beats_per_frame` (audio f32), the same as Polarity's Step Sequencer; Probe Transport loaded and worked. Note input: the first note proxy in the root (`proxy_in_ports` index 1, class 61), wired by letting the connection own the proxy and the root slot reference it, into an `event_inport NoteEvent`; Probe Notes loaded and worked. Tempo in BPM = beats_per_frame x samplerate x 60. Velocity scale (0 to 1 or 0 to 127) was not reported; check before relying on it. Earlier note: see [modulator-structure.md](modulator-structure.md) (experiments 4 and 5). Polarity's permission to use his repo is his reply relayed by Andy (2026-12-18); there is no LICENSE file and Andy decided not to ask for one, so keep copied code in separate files headed with his name, the repo and the date.
- **Panel items in a modulator's Detail panel (Andy, 2026-12-18, Bitwig 6.1.10 via Patchbay).**
  - **Choices:** a popup chooser (1714) works. So does a button group (1712), horizontal or vertical, set with is_horizontal Bool, break_count Byte 0, label_style Byte 0, button_style Byte 0 and color Int16 6 (Probe Buttons).
  - **Lit symbols:** an image item (1719) with inline `svg_data`, made visible by a panel expression `MODE == i` (attribute 6309), shows and hides with a choice. Probe Lit: a dim row with the AR symbol lit.
  - **Images:** inline SVG draws, scales to its rect, and keeps the SVG's own colours (Probe Image).
  - **Stacking:** later items draw on top of earlier ones. An image drawn before a knob shows behind it; one drawn after it hides it.
  - **Guessed image fields do nothing:** color#6521, opacity#6768 and scale#6767 made no visible difference (Probe Image Color). Put colours in the SVG itself.
  - **Text:** labels and button-group captions are cut off with "..." when the rect is too narrow.
  - **Images over buttons:** an SVG over a button group draws over the button text, so leave the button titles empty if a symbol replaces them. Whether clicks pass through to the button was not reported.
- **Animated display in a modulator (Andy, 2026-12-18, Bitwig 6.1.10 via Patchbay).**
  - **What works:** a drawing component (5512, SkSL in field #16316) fed from a `f32<4>` core output animates live through a drawing surface item (5517). It does so both in the collapsed 17x17 slot and in the Detail panel (Probe Scope), and the white dot follows the output.
  - **Pop-out buttons:** a popup-panel button (1726) draws as a small pop-out icon (↗) in its rect's top-left corner, not as a button filling the rect. Its title ("Big") was not shown.
  - **Clicking the icon** (in the slot or in Detail) opens the target panel as a floating window titled with the device name, with a close button. The drawing fills it and animates.
  - **Not resizeable by default.** Probes Resize Grid and Resize Surface set the panel fields `width_is_resizeable#10404` and `height_is_resizeable#10405` (Bool, names from the codec's names list) on the Big panel. Surface also makes the drawing surface Big's root item, with no grid around it.
  - **Resize Grid (Andy):** the flags work. The window can be dragged larger, but the drawing inside the grid stays at its fixed size in the top-left.
  - **Resize Surface (Andy):** the window resizes and the drawing grows with it.
  - **The expand arrow cannot open a window (Andy, Probe Expand Window).** With `detail_panel` pointing at the resizeable bare-drawing panel, the arrow still shows it inside the device chain, as a small strip beside the slot, not as a window. Keep `detail_panel` on a normal grid panel, and open the window from a 1726 button.
  - **Only the ↗ icon opens the window (Andy).** Clicking elsewhere on the slot drawing does what the expand arrow does (shows the expanded panel), so the 1726 item's rect is not all clickable. Place the ↗ where it is easy to find.
  - **Recipe for a Curves-style pop-out:** a panel whose `root_item#6212` is the drawing surface itself (5517, no grid), with both resizeable flags on. Open it from a 1726 button in the slot and/or Detail. The shader should draw from `iResolution` so it fills any size.
- **A whole front panel in the pop-out window (Andy, 2026-12-18, Probe Front Panel, 72x53).**
  - **The slot:** four arrows (2x2, 8x5 each) and the ↗ fit in 17x17. With no `detail_panel` (left NullObject), Bitwig shows no expand arrow.
  - **The window:** a knob, a popup, a horizontal button group, lit symbols following Mode, an SVG image and a second live drawing all draw and work. They draw on top of a full-window background drawing.
  - **Modulation works in the window:** an LFO in the same device mapped onto the knob there, showing the modulation ring. So controls kept only in the pop-out window can still be modulated, and the expand arrow is not needed.
  - **Recall:** the mapping onto the window's knob survives save, full close and reopen.
  - **Size:** a 48x90 window (Probe Front Tall) opens and works, so the pop-out panel is not limited to a device panel's 53 rows.
  - **Not resizeable,** since the resizeable flags were off. Turning them on would only add empty space, because a grid does not scale (Probe Resize Grid). Keep the front panel fixed size.
- **LEDs (Andy, 2026-12-18).**
  - **Drawn LEDs work (Probe LED Drawn).** SkSL LEDs, green for positive and red for negative, follow the outputs. Both work as one row-drawing and as separate one-LED drawings. A drawing that returns `half4(0)` outside the LED is transparent: whatever is below shows through.
  - **SVG `<text>` draws.**
  - **A full-window background SVG did not fill its 48x90 rect.** It drew at about its own width and height (144 x 270 px), centred in the rect. So an image is drawn at its SVG's intrinsic size, at least when that is smaller than the rect. 
  - **Probe SVG Size answered it:** an image is drawn at its **viewBox** size, one viewBox unit per pixel at 100%. Its `width` and `height` are ignored. Circles with viewBox 16 x 16 drew the same size whether width/height said 8, 24, 48 or 200 px, or were left out. A 10x width/height on the background changed nothing. The image is centred in its rect and is not scaled to fit it. From Andy's screenshot, one grid unit is about 4 px. So to fill a rect of W x H grid units, use `viewBox="0 0 4W 4H"`. Probe LED Button checks this scale by drawing outlines at every control's rect.
  - **Probe LED Button (Andy):** the controls sit at 4 px per grid unit, as predicted. The full-window background (viewBox exactly 4W x 4H, the rect's size) drew about 12 units (48 px) too far right, though its vertical position was right. Small images land where expected. So the plain plate is now a drawing, which fills its rect exactly, and SVGs are kept for small legends and symbols (Probe LED Click). All five LED-button looks worked. Andy wants the clones' style: a round LED you click, its ring lit in the setting's colour, with the legend in matching colours.
  - **Built-in LED (1723):** its `color#10432` is an enum (`display_color`). Bitwig rejects 14 ("Unknown enum value with id 14"). The values 0 to 12 even were read without error, and so were the guessed `value_led_atom` (189) fields (settings with a connection from a core output, channel_count, oversampling, preset_identifier, `value#477` Double). Rebuilt with colours 0 to 12, it loads, but every built-in LED draws yellow whatever the colour value (Andy). So use drawn (SkSL) LEDs, which take any colour.
- **Button-group and popup styles (Andy, 2026-12-18, Probe Cycle Styles).** A colour-LED picture shown by `MODE == i` follows the choice. Looks:
  - **Button group (1712) `button_style`:** 0 and 4 are framed buttons with the selected one white. 1 is plain text with the selected one bright. 2 and 3 are plain text in other tones.
  - **Popup (1714) `style`:** 0 and 4 are framed with a ▾. 1 is ▾ with no frame. 2 is a dark box with text. 3 is plain text. 5 is underlined in orange. 6 is "◀ Loop ▶", a stepper. 7, the one we use, is text with no frame.
  - **All of these styles change the choice (Andy).** Every button-group style and every popup style changed Mode, and the colour LED followed it. So any of them can sit next to a drawn colour LED as its click control. The overall look could not be judged, because the background SVG drew as a narrow box (see LEDs, above).
- **A toggle (1702) bound to a three-way choice does not change it (Andy, Probe Cycle Toggle).** Clicking any of styles 0 to 3 left Mode on AD, and the colour LED stayed green. Toggle styles look like this: 0 is a framed button, 1 a dark box, 2 and 3 plain text. Toggles are for booleans only.
- **Bitwig only resolves an `ObjectRef` to an object it has already read (2026-12-18).**
  - **The error:** Probe Scope failed to load with "Index 74 out of bounds for length 66". A popup-panel button (1726) in Main referred to the Big panel, which came later in the file.
  - **The fix:** the first item that needs an object owns it inline, and later uses refer back to it, as the note-proxy wiring does. The panel list can hold an `ObjectRef` entry.
  - **Order:** Main must stay the first panel, because the root has no main-panel field. `detail_panel` is read after `panels`, so it can refer to any panel.
  - **Check before shipping a device:** walk the document in read order and confirm no reference points forward. Every device that loads passes this check.
- **Click-to-cycle (Polarity's Step Sequencer pattern): WORKS (Andy, 2026-12-19, Probe Cycle Read).** The SVG LED (trigger under SVG ring pictures, writer core reading the parameter it writes) "works perfectly": one click steps the mode, no menu. The read-back loop loads fine, so use Cycle Read's wiring, not Cycle Count's own counter (which can drift). The shader-drawn LED and the bare trigger were not reported as working; use SVG LEDs.
  - **The pattern:**
    - A `trigger_value_atom` (239) is shown by a `trigger_panel_item` (1880) placed UNDER a drawing. Clicks pass through drawings.
    - The trigger fires an `event_inport void` in a second core.
    - That core runs `send x value;` on an `event_outport f32`, wired as the inport of a `settable_decimal_value_atom` (2037), which sets the parameter.
    - Booleans cannot be event-written.
  - **Probe Cycle Read:** the writer core reads the parameter it writes (a loop in the graph). Does it load, and does a click step the setting?
  - **Probe Cycle Count:** the writer keeps its own count (no loop). The likely drawback: it can drift from the parameter after automation or a project reload.
  - **Probe LED Click:** does a click on an SVG LED reach a popup under it?
    - **Answer (Andy, 2026-12-19, screenshot): yes, but it opens the popup's drop-down menu.** Dragging changes the value. The same happens for popup styles 3 and 2 on their own. The LED ring looks right and lights in the setting's colour.
    - So clicks do pass through drawings, but a popup cannot give a plain click-to-step. Only the trigger route (Cycle Read/Count) can.
  - Helpers for all of this are in `lambda-core/builder/panel.py` (`trigger_atom`, `settable`, `writes`, `extra_core`, `Window.trigger`).
- **λ Ebb rev 5 in Bitwig (Andy, 2026-12-19, screenshot).**
  - **A drawing reads two core outputs.** The curve drawing's second input (`audioMedium`, wired as the drawing's second connection) carries the level, and the curve drew at full level. So `audioMedium` works in a modulator, and one drawing gets 8 floats.
  - **The whole window drew as laid out:**
    - the shader plate;
    - SVG text legends at 8 px, readable;
    - symbol SVGs scaled into small rects;
    - knobs with no title, steppers, a popup, name fields;
    - the curve and the bar drawings.
    - No overlaps, and nothing clipped at the edge with a 1-unit margin.
  - **Stepper (popup style 6) text is cut sooner than the 2-units-per-character budget predicts.** "Medium" in 16 units showed "Med...". "Frequency" in 26 and "Looping" in 20 showed in full. The arrows and the bold text take more room.
  - **Andy dislikes ◀ name ▶ steppers for the modes.** He wants the LED buttons (a round button whose ring lights in the setting's colour, the coloured discs as its legend), clicked to cycle. A 3 x 3 LED ring is too small to read as a button.
- **λ Ebb rev 6 in Bitwig (Andy, 2026-12-19, screenshot): click writes inside the main core failed.** Rev 6 put the cycle_ event inports and four set_ event outports in Ebb's main core (7 audio outputs plus 4 event outputs). Only the Range LED responded, and the curve display read all zeros (drawn green = ramp mode 0, pulse width 0, level 0, while the Ramp LED showed Looping). Rev 7 goes back to the probe's layout: one small writer core per LED, its display output fed into the plate drawing so it has a consumer. If the display is still dead in rev 7, suspect NITRO014 (four or more audio outputs on one core) next.
- **λ Ebb rev 7 and 8 (Andy, 2026-12-19): only the 0..1 mode steps.** With a writer core per LED (rev 7), and again with the main core reading the writers instead of the parameters (rev 8), Range (0..1) stepped but Ramp (0..2) and Output (0..3) did not. The built document was checked: all four are wired identically, so the value range is the only difference. Working theory: an event write to a settable decimal, or the core's read of it, is on Bitwig's 0..1 normalised scale. Unexplained: Probe Cycle Read's 0..2 Mode stepped. Rev 9 stores every mode as 0..1 in steps (Ramp 0, 0.5, 1; Output 0, 0.25, 0.5, 0.75); LED expressions then compare with decimals ("RAMP_MODE == 0.5"), which is untested.
- **Probe LED Toggle: 0..1 storage and decimal show-when WORK (Andy, 2026-12-20).** One LED button wired exactly as rev 9's Ramp (writer core reading and writing a settable 0..1 Mode stored as 0, 0.5, 1; trigger under the SVG ring; rings shown by "MODE == 0.5" and so on) stepped green, amber, magenta and back, one click per step. So rev 9's button pattern is sound; any LED that still fails in Ebb is down to something else in Ebb's document.
- **Probe LED Four: four settings with off first, under a fixed legend, WORK (Andy, 2026-12-20: "perfect").** Same wiring with four values stored as 0, 0.25, 0.5, 0.75 (rev 9's Output): dark, green, amber, magenta and back. The three Output symbols sat above the LED in their own colours as a fixed legend (never lit or dimmed; the LED alone shows the setting), drawn with `Window.symbol`, with no overlap.
- **The tools that keep a window right** (all in `lambda-core/builder`):
  - `layout.py`: the build refuses any overlap, any item touching the window edge, and text that cannot fit.
  - `preview.py`: an offline picture of the window as Bitwig places things. Run `lambda-tides2/device/preview.py <folder>` and look before handing a build to Andy.
  - `lambda-tides2/tools/check_curve.py`: proves the display formulas match the wave tables.
  - `lambda-tides2/tools/panel_symbols.py`: cuts symbols from the panel PDF's "impression" layer.

## Other references

- **Macro 24** (github.com/mindbpsytrance-ctrl/macro-24): Plaits ported to a native Nitro device on top of the blueprint, checked sample by sample against the upstream C++. The model for our "port, then prove" approach. Linux 6.1.7 only. Fast-math drift of -30 to -50 dB after seconds on chaotic patches.
- **bitwig-nitro-tools** (blakebratcher): decrypts and decompiles Bitwig's own modules. Grey area under Bitwig's terms: do not use it, and never commit decompiled code or keys.
- zezic/bitwig-device-hacks: archived 2017 MathX modulator hack, historical only.
