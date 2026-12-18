# λ-series UI design rules

Owner: Victor (visual designer). Created 2026-12-18; rev 3 the same day (D3: the Main panel is the collapsed slot). Applies to every λ-series modulator. All platform facts below were checked in Bitwig 6.1.10 with Patchbay or in the blueprint's lint rules ([modulator-structure.md](modulator-structure.md), [nitro-notes.md](nitro-notes.md)); anything not tested says so. Values are read as numbers, not from arrow colours (Andy's test note, 2026-12-18: arrow colour is not a reliable indicator).

Audience: Bitwig modders who know Patchbay. Clear and compact beats decorative.

## 1. Grid and panels

- **Main panel = the collapsed modulator slot** (D3). 17 wide, at most 17 tall (PANEL016), drawn about 50 x 60 pixels in the device chain, so roughly 3 pixels per grid unit. It holds only what must be reachable without expanding: the output arrows, and their number labels if they stay legible. Every item satisfies x + width <= 17 and y + height <= 17. Items may touch but never overlap.
- **Detail panel = the expanded panel**, opened with Bitwig's own expand arrow on the modulator. 35 x 53 is the known-good size (Polarity's Key Quantizer); a smaller or larger size is untested. It carries the device's full front panel, then the setup band (section 3).
- **Mapping arrow: at least 5 wide x 3 tall** (PANEL017). 5 x 3 worked in the probes; on the Main panel use the largest rectangle the 2 x 2 grid allows (8 x 5) so the arrows are easy to grab. Whether the same output's arrow can also appear on the Detail panel is untested; arrows stay on Main only.
- **Output arrows:** one arrow per output, tested up to 8 from one core, in reading order (1 2 / 3 4), each with its number label directly above.
- **Name field:** a text field bound to the output's name. Default text is one word of 10 characters or fewer (PANEL019). Name fields live on the Detail panel.
- **Text length.** The width of text in grid units is untested. Rule until probed: allow one grid unit per character and keep every label at or under its width.

## 2. Layout of the Detail panel: follow the hardware

The Detail panel is the front panel. Position controls as on the original, scaled to 35 x 53 (horizontal: panel width = 35 units, 0.494 units per mm on a 70.8 mm panel; vertical: 53 units over the panel height, 0.412 units per mm on a 128.5 mm panel; the portrait panel fits well). Where Andy has allowed it (section 9, D1), copy the knob and button arrangement as exactly as the grid allows and keep the hardware's left-right symmetry exact. Where minimum sizes force a control away from its hardware spot, move it outwards symmetrically and say so in the device spec.

CV jacks and attenuverters are not drawn (D1): the user maps a Bitwig modulation arrow onto the knob. Trigger and clock jacks become the Gate and Clock popups of the setup band.

Never copy the original artwork (logo, name, lettering, decoration, the drawing itself); the one exception is the panel symbols under D2, taken from the licensed drawing with attribution. The original brand and module name never appear on a panel.

## 3. Setup band (consistency across devices)

Below the front panel, starting at the first free row, every device has the same block in the same arrangement (x positions fixed; y offset from the band's top row `b`):

| Control | Title (x, y, w, h) | Control rectangle |
|---|---|---|
| Gate source (Off, Notes) | (0, b, 12, 3) "Gate" | popup (0, b+3, 12, 3) |
| Clock source (Free, Host tempo, Notes) | (13, b, 12, 3) "Clock" | popup (13, b+3, 12, 3) |
| Clock base (Host tempo note unit) | (13, b+6, 12, 3) "Base" | popup (13, b+9, 12, 3) |
| Output names | (0, b+13, 12, 3) "Names" | text fields 17 x 3 at (0, b+16), (18, b+16), (0, b+19), (18, b+19), in arrow order |

A device without Clock or Gate leaves that block empty rather than moving the others. Device-specific setup controls go in the free cells at x 26 to 35 of the band. The clock choices are the shared scheme in CLAUDE.md: **Free**, **Host tempo**, **Notes**; the first entry is the default. The rows below the names are kept for a symbol legend (D2).

## 4. Control kinds and sizes

Sizes below are minimums proven in Polarity's Key Quantizer Detail panel; 5 x 4 knobs and 5 x 2 popups were tried in λ Ebb rev 2 and were unreadable in the collapsed slot.

| Kind | Size | Notes |
|---|---|---|
| Knob, large | 11 x 9 | for the hardware's large knobs. `knob_size` 1, `knob_style` 3 are the builder's tested values; whether a bigger `knob_size` draws a bigger knob in the same cell is untested |
| Knob | 9 x 8 | smallest knob used. Title drawn in the knob, at most as many characters as the cell is wide |
| Selector (popup chooser) | at least 12 x 3 | Key Quantizer uses 12 x 5 and 31 x 5. Title label directly above |
| Label | width as needed x 3 | one line |
| Mapping arrow | 8 x 5 on Main (minimum 5 x 3) | label 8 x 3 above it |
| Text field (name) | 17 x 3 | default one word, 10 characters or fewer |
| Toggle | not used yet | |
| Display (shader or `f32<4>` output) | any | Costs DSP; only on Andy's request |
| Symbol image (`image_panel_item`, class 1719) | reserved cell per group | Exists in the document format (`svg_data`, `color`, `scale`, `opacity` fields); **untested**. Not built until the image probe in docs/ui/lambda-ebb.md section 5 passes. A panel must be complete without its symbols |

## 5. Colour

Colours are Bitwig's port colour indices, not RGB. What the builder (`lambda-common/modulator_build.py`, `modulator.py`) sets:

| Field | Type | Value used | Where |
|---|---|---|---|
| `port_color` | Int16 | 6 | each mapping source (the arrow's colour) |
| `label_color`, `pie_color` | Int16 | 6 | knob |
| `color` | Byte | 6 | label, toggle |
| `title_color`, `accent_color` | Byte | 6 | panel title, device accent |

Only index 6 has been built and loaded. **Which other indices exist and what they look like is untested.** Rules until a colour probe is done:

- Every control and arrow uses index 6, the family accent. A panel with one colour is the baseline.
- Colour is never the only carrier of meaning (the arrow colour test shows it is not reliable anyway); the label says the function.
- Proposed role colours once the probe shows the palette (design intent, not yet usable): one colour for pitch and rate controls, one for shape controls, one for level controls, one for gates and triggers, one for outputs. A device reuses the same role colours as every other device.
- Probe to request: a throwaway modulator with eight knobs set to indices 0 to 7 and eight with 8 to 15, then record what Andy sees.

## 6. Label style

- Function words only, sentence case, the hardware's word where it fits the cell: Range, Output, Ramp, Frequency, Shape, Slope, Smooth (Smoothness is 10 characters in a 9-wide knob), Shift.
- Never the original module's name, its brand, or its slogans.
- Output labels on Main are neutral numbers (1 to 4) because what an output carries changes with the device's mode, and run-time label changes are untested. The Detail panel names are the user's own.
- Mode popups show their current value as text; entries use the plain mode names (AD, Looping, AR; Gates, Amplitude, Slope/Phase, Frequency).

## 7. Reading values (testing note)

Value checks use the number shown (mapping amount, knob value popup), not the colour of an arrow.

## 8. Open items

- Text width per grid unit, a bigger knob in the same cell, other Detail panel sizes, colour indices: untested; each has a probe described above or in the device spec.
- Whether one output's mapping arrow can appear on both panels: untested.
- Whether a panel can show an SVG symbol (image item), and whether an image can sit under a knob: probe in docs/ui/lambda-ebb.md section 5.
- Whether the number labels on Main are legible at about 3 pixels per unit: Andy checks; if not, drop them and make the arrows 8 x 8.

## 9. Decision log

| Id | Date | Decision | Who, and why | Scope |
|---|---|---|---|---|
| D1 | 2026-12-18 | Copy the original's knob and button layout as exactly as Bitwig's grid allows, with the same plain function words as labels (Frequency, Shape, Slope, Smoothness, Shift). The CV jacks and attenuverters are not drawn (a jack plus attenuverter is a modulation destination: the user maps a Bitwig modulation arrow onto the knob); the outputs are the arrows. | Andy: "There are multiple Tides clones available on the Eurorack market, with the exact panel layout and labelling as the original, just with a different name", so the layout itself may be copied. | λ Ebb. The same reasoning applies to any module with clones on the market; confirm with Andy per module. Still out: upstream names and brand on panels, names and IDs; the drawing, logo and lettering |
| D2 | 2026-12-18 | Copy the original's panel symbols (the small pictograms for range, output mode, ramp mode and the knob scales). Taken only from the CC-BY-SA 3.0 panel drawing in `third_party/eurorack/<module>/hardware_design/panel/`, never traced from a manual picture or photo. Derived symbol files stay CC-BY-SA 3.0 and are marked so; attribution "Panel symbols adapted from the Tides 2 panel design by Emilie Gillet (Mutable Instruments), CC-BY-SA 3.0" goes in the repo's licence notes, not on the panel. | Andy: the symbols are "quite intrinsic to the idea". Licence checked by the main session (third_party/eurorack/README.md: "Hardware: cc-by-sa-3.0"). | Replaces the blanket "never copy upstream artwork" rule for these symbols only. Logo, module name, wordmark, lettering (including the output digits) and decorative bands stay out. Waits on the image probe |
| D3 | 2026-12-18 | The 17 x 17 Main panel is the collapsed modulator slot (about 50 x 60 pixels). It carries only what must be reachable without expanding: for λ Ebb the four output arrows and their 1 to 4 labels. The full front panel goes on the expanded Detail panel (35 x 53), with Key Quantizer's proven sizes as minimums (knobs 9 x 8 or 11 x 9, popups at least 12 x 3, labels 3 high). | Andy loaded λ Ebb rev 2 (commit 9e8d4fd): in the collapsed slot all 19 items overlapped and nothing was readable. Andy: "Bitwig modulators have an expand arrow that opens a larger panel out." | Every λ-series modulator. Supersedes the rev 2 rule that the Main panel is the performance surface |
