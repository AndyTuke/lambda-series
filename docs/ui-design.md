# λ-series UI design rules

Owner: Victor (visual designer). Created 2026-12-18. Applies to every λ-series modulator. All platform facts below were checked in Bitwig 6.1.10 with Patchbay or in the blueprint's lint rules ([modulator-structure.md](modulator-structure.md), [nitro-notes.md](nitro-notes.md)); anything not tested says so. Values are read as numbers, not from arrow colours (Andy's test note, 2026-12-18: arrow colour is not a reliable indicator).

Audience: Bitwig modders who know Patchbay. Clear and compact beats decorative.

## 1. Grid and panels

- **Main panel: 17 wide, at most 17 tall** (PANEL016). Units are Bitwig grid units. Every item satisfies x + width <= 17 and y + height <= 17. Items may touch but never overlap.
- **Mapping arrow: at least 5 wide x 3 tall** (PANEL017). The native arrow has a fixed size; a bigger rectangle only wastes room. Use exactly 5 x 3.
- **Output arrows:** one arrow per output, tested up to 8 from one core. Arrows are fixed rectangles, so an arrow's label is a separate label item placed to its right. Arrows are laid out in reading order (1 2 / 3 4), two per row, each arrow with a 3 x 3 label cell to its right.
- **Name field:** a text field bound to the output's name. Default text is one word of 10 characters or fewer (PANEL019). Name fields are not placed on the Main panel (no room); they live in the Detail panel (section 3).
- **Detail panel:** the larger second panel opened from the Main panel. 35 x 53 is the known-good size (Polarity's Key Quantizer); a smaller size is untested. Content starts at the top left; the rest stays empty.
- **Text length.** The width of text in grid units is untested. Rule until probed: allow one grid unit per character at the default font and keep every label at or under its width. Labels are function words only (Shape, Slope, Smooth, Shift).

## 2. What goes on the Main panel

The Main panel is the performance surface: the knobs that are worth reaching for, the mode selectors that change what the knobs do, and every output arrow. Anything set once and left (clock source, gate source, tempo base, names) goes to the Detail panel.

Follow the hardware: position controls in the same relative order as on the original front panel, compressed to the grid (horizontal scale: panel width = 17 units; vertical is squeezed because the grid is square, so keep order and grouping, not exact distances). Where Andy has allowed it (section 9, D1), copy the knob and button arrangement as exactly as the grid allows, and keep the hardware's left-right symmetry exact. Never copy the original artwork (logo, name, lettering, decoration, the drawing itself); the one exception is the panel symbols under D2, taken from the licensed drawing with attribution. The original brand and module name never appear on a panel.

Standard Main-panel bands, top to bottom, used by every modulator that has them:

1. Selector row (labels one unit high, popups two high) at the top.
2. Knob rows (knobs 5 x 4 each).
3. Output arrows at the bottom, two per row (5 x 3 plus a 3 x 3 label).

## 3. Detail panel: fixed places (consistency across devices)

The same control is in the same place on every device. Rectangles (x, y, width, height):

| Control | Label | Control rectangle |
|---|---|---|
| Clock source (Free, Host tempo, Notes) | "Clock" at (1, 1, 10, 1) | popup at (1, 2, 12, 2) |
| Clock base (Host tempo note unit) | "Base" at (14, 1, 10, 1) | popup at (14, 2, 12, 2) |
| Gate source | "Gate" at (1, 5, 10, 1) | popup at (1, 6, 12, 2) |
| Output names | "Names" at (1, 9, 10, 1) | four text fields 10 x 2 at (1, 10), (12, 10), (1, 12), (12, 12) |

A device that has no Clock or no Gate leaves that block empty rather than moving the others up. Device-specific extra controls go below y = 15, in rows of two. The clock choices are the shared scheme in CLAUDE.md: **Free**, **Host tempo**, **Notes**. The first entry is the default.

## 4. Control kinds and sizes

| Kind | Size on Main | Notes |
|---|---|---|
| Knob | 5 x 4 | `knob_size` 1, `knob_style` 3 (the values the builder uses; they are the only ones tested). Title drawn in the knob. A smaller cell is untested |
| Selector (popup chooser) | 5 x 2 | Label item one unit high directly above it |
| Mapping arrow | 5 x 3 | Label item 3 x 3 on its right |
| Label | any, one line | Left aligned over a selector, centred beside an arrow |
| Toggle | 5 x 2 | Not used yet |
| Display (shader or `f32<4>` output) | any | Costs DSP; only on Andy's request |
| Symbol image (`image_panel_item`, class 1719) | 1 unit per symbol, in a strip | Exists in the document format (`svg_data`, `color`, `scale`, `opacity` fields); **untested**. Not built until the image probe in docs/ui/lambda-ebb.md section 5 passes. A panel must be complete without its symbols |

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

- Function words only, sentence case, one word where possible: Range, Output, Ramp, Frequency (shown as Freq if it does not fit), Shape, Slope, Smooth, Shift.
- Never the original module's name, its brand, or its slogans.
- Output labels are neutral numbers (1 to 4) because what an output carries changes with the device's mode, and run-time label changes are untested. The Detail panel names are the user's own.
- Mode selectors show their current value as text (the popup does this); the popup's entries use the plain mode names (AD, Looping, AR).

## 7. Reading values (testing note)

Value checks use the number shown (mapping amount, knob value popup), not the colour of an arrow.

## 8. Open items

- Text width per grid unit, knob minimum size, smaller Detail panel sizes, popup minimum height, colour indices: all untested; each has a probe described above or in the device spec.
- Whether a panel can show an SVG symbol (image item), and whether an image can sit under a knob: probe in docs/ui/lambda-ebb.md section 5.

## 9. Decision log

| Id | Date | Decision | Who, and why | Scope |
|---|---|---|---|---|
| D1 | 2026-12-18 | Copy the original's knob and button layout as exactly as Bitwig's grid allows, with the same plain function words as labels (Frequency, Shape, Slope, Smoothness, Shift). The CV jacks and attenuverters are not drawn (a jack plus attenuverter is a modulation destination: the user maps a Bitwig modulation arrow onto the knob); the outputs are the arrows. | Andy: "There are multiple Tides clones available on the Eurorack market, with the exact panel layout and labelling as the original, just with a different name", so the layout itself may be copied. | λ Ebb. The same reasoning applies to any module with clones on the market; confirm with Andy per module. Still out: upstream names and brand on panels, names and IDs; the drawing, logo and lettering |
| D2 | 2026-12-18 | Copy the original's panel symbols (the small pictograms for range, output mode, ramp mode and the knob scales). Taken only from the CC-BY-SA 3.0 panel drawing in `third_party/eurorack/<module>/hardware_design/panel/`, never traced from a manual picture or photo. Derived symbol files stay CC-BY-SA 3.0 and are marked so; attribution "Panel symbols adapted from the Tides 2 panel design by Emilie Gillet (Mutable Instruments), CC-BY-SA 3.0" goes in the repo's licence notes, not on the panel. | Andy: the symbols are "quite intrinsic to the idea". Licence checked by the main session (third_party/eurorack/README.md: "Hardware: cc-by-sa-3.0"). | Replaces the blanket "never copy upstream artwork" rule for these symbols only. Logo, module name, wordmark, lettering (including the output digits) and decorative bands stay out. Waits on the image probe |
