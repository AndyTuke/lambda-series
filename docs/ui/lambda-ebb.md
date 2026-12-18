# λ Ebb: layout spec

Owner: Victor. 2026-12-18 (rev 2: exact knob layout and panel symbols, Andy's decisions of 2026-12-18). Device display name: `λ Ebb` (Greek lambda, space, Ebb). A mono modulator with four outputs, ported from the Tides 2 firmware (folder `lambda-tides2`); panel text carries function words only. Rules: [docs/ui-design.md](../ui-design.md) (decisions D1 and D2 in section 9). What each control does: [docs/research/tides2.md](../research/tides2.md).

Decisions in force: Low and Medium ranges only; Free mode idles until a gate arrives; Gate source defaults to Notes; Clock source has Free, Host tempo, Notes; mono; four output arrows from one core; outputs 0 to 1 (AD, AR), -1 to +1 (Looping), gates 0 or 1. The hardware's CV jacks and attenuverters are not drawn: a jack plus attenuverter is a modulation destination, and in Bitwig the user maps a modulation arrow onto the knob itself (Andy). The four outputs are the four arrows.

Layout rule for this device (ui-design.md D1): the Main panel copies the original's knob and button arrangement as exactly as the 17 x 17 grid allows, as the Eurorack clones of this module do. Positions only, built from Bitwig's own controls; no upstream artwork except the panel symbols under D2.

## 1. Hardware control positions

From `third_party/eurorack/tides2/hardware_design/panel/tides2.ai` (CC-BY-SA 3.0), panel 70.8 x 128.5 mm, x and y from the top-left. `tools/panel_holes.py` as committed finds no holes in this drawing: it tests the stroke red as "cyan below 0.1" and this drawing's red has cyan 0.163 (CMYK 0.163, 1, 0.917, 0.066). A copy with the limit raised to 0.2 (`local/panel_holes_loose.py`, not a repo file) gives the list below. Fix proposed for Claude: change `stroke[1][0] < 0.1` to `< 0.2` in `tools/panel_holes.py`. Roles from the manual's panel diagram (letters A to H, see docs/ui-references.md).

Target grid centre = mm x 17/70.8 (0.240 units per mm) on both axes, before the vertical squeeze.

| Hardware control | Centre (mm) | Hole (mm) | Hardware grid centre | λ Ebb grid centre | Off by (x, y) |
|---|---|---|---|---|---|
| A Range button | 7.43, 16.15 | 5.2 | 1.8, 3.9 | 2.5, 2.0 (popup) | +0.7, squeezed |
| Range LED | 13.81, 16.15 | 3.1 | 3.3, 3.9 | (popup shows value) | |
| B Output mode button | 63.32, 16.15 | 5.2 | 15.2, 3.9 | 14.5, 2.0 (popup) | -0.7, squeezed |
| Output mode LED | 56.95, 16.15 | 3.1 | 13.7, 3.9 | (popup shows value) | |
| C Ramp mode button | 35.38, 38.70 | 5.2 | 8.5, 9.3 | 8.5, 5.0 (popup) | 0, squeezed |
| Ramp LED | 35.38, 33.45 | 3.1 | 8.5, 8.0 | (popup shows value) | |
| D Frequency (large) | 16.32, 33.45 | 7.5 | 3.9, 8.0 | 3.5, 5.0 | -0.4, squeezed |
| E Shape (large) | 54.42, 33.45 | 7.5 | 13.1, 8.0 | 13.5, 5.0 | +0.4, squeezed |
| F Slope | 11.58, 60.60 | 7.5 | 2.8, 14.6 | 2.5, 9.0 | -0.3, squeezed |
| G Smoothness | 35.38, 55.55 | 7.5 | 8.5, 13.3 | 8.5, 8.0 | 0, squeezed |
| H Shift/Level | 59.17, 60.60 | 7.5 | 14.2, 14.6 | 14.5, 9.0 | +0.3, squeezed |
| Five attenuverters | y 80.60 | 6.8 | | not drawn | |
| 12 jacks (rows y 96.5, 111.1) | | 6.5 | | not drawn; Trig and Clock become the Detail selectors | |
| Outputs 1 to 4 | x 29.68, 41.12, 52.57, 64.02 at y 111.10, LEDs y 104.75 | 6.5 | 7.1 to 15.4, 26.7 | four arrows, 2 x 2 | see section 2.2 |

Horizontal positions match within 0.7 units, and the left-right symmetry about the panel's centre line (35.4 mm = grid 8.5) is exact: Frequency and Shape mirror at 3.5 and 13.5, Slope and Shift at 2.5 and 14.5, Ramp and Smoothness on the centre line. Vertical relations kept: Range and Output on one top row; Frequency, Ramp mode and Shape on the next band; Smoothness raised above Slope and Shift (hardware 5.05 mm = 1.2 units higher; here 1 unit).

## 2. Main panel (17 x 17)

Colour index 6 on everything (the only index tested; see ui-design.md section 5). Knobs: `knob_size` 1, `knob_style` 3, title drawn in the knob. Selector entries in brackets. Items 3, 6 and 8 are symbol images (ui-design.md D2): they wait for the image probe (section 5) and are left out of the build until it passes; every other item builds now, and the panel is complete without them.

| # | Control | Kind | Label | x | y | w | h | Colour |
|---|---|---|---|---|---|---|---|---|
| 1 | Range title | label | Range | 0 | 0 | 5 | 1 | 6 |
| 2 | Range | selector | (Low, Medium) | 0 | 1 | 5 | 2 | 6 |
| 3 | Range symbols | image (pending) | symbols R1, R2 | 5 | 1 | 2 | 1 | 6 |
| 4 | Output title | label | Output | 12 | 0 | 5 | 1 | 6 |
| 5 | Output mode | selector | (Gates, Amplitude, Slope, Frequency) | 12 | 1 | 5 | 2 | 6 |
| 6 | Output symbols | image (pending) | symbols O1, O2, O3 | 9 | 1 | 3 | 1 | 6 |
| 7 | Ramp title | label | Ramp | 6 | 2 | 5 | 1 | 6 |
| 8 | Ramp symbols | image (pending) | symbols M1, M2, M3 | 7 | 3 | 3 | 1 | 6 |
| 9 | Ramp mode | selector | (AD, Looping, AR) | 6 | 4 | 5 | 2 | 6 |
| 10 | Frequency | knob | Freq | 1 | 3 | 5 | 4 | 6 |
| 11 | Shape | knob | Shape | 11 | 3 | 5 | 4 | 6 |
| 12 | Slope | knob | Slope | 0 | 7 | 5 | 4 | 6 |
| 13 | Smoothness | knob | Smooth | 6 | 6 | 5 | 4 | 6 |
| 14 | Shift | knob | Shift | 12 | 7 | 5 | 4 | 6 |
| 15 | Output 1 | arrow | | 0 | 11 | 5 | 3 | 6 |
| 16 | Output 1 label | label | 1 | 5 | 11 | 3 | 3 | 6 |
| 17 | Output 2 | arrow | | 9 | 11 | 5 | 3 | 6 |
| 18 | Output 2 label | label | 2 | 14 | 11 | 3 | 3 | 6 |
| 19 | Output 3 | arrow | | 0 | 14 | 5 | 3 | 6 |
| 20 | Output 3 label | label | 3 | 5 | 14 | 3 | 3 | 6 |
| 21 | Output 4 | arrow | | 9 | 14 | 5 | 3 | 6 |
| 22 | Output 4 label | label | 4 | 14 | 14 | 3 | 3 | 6 |

Rough picture (one character per grid unit, rows 0 to 10; `s` = symbol cell, `.` = empty):

```
x  0123456789ABCDEFG
0  RRRRR.......OOOOO      Range / Output titles
1  rrrrrss..sssooooo      popups, Range and Output symbols
2  rrrrr.TTTTT.ooooo      Ramp title
3  .FFFFF.sss.SSSSS.      Freq, Ramp symbols, Shape
4  .FFFFFmmmmmSSSSS.      Ramp popup
5  .FFFFFmmmmmSSSSS.
6  .FFFFFGGGGGSSSSS.      Smooth starts
7  LLLLL.GGGGG.HHHHH      Slope, Shift
8  LLLLL.GGGGG.HHHHH
9  LLLLL.GGGGG.HHHHH
10 LLLLL.......HHHHH
```

Output-mode entry names: the hardware modes are Gates, Amplitude, Slope/Phase and Frequency; the entry for the third is written "Slope" to fit 5 units. Frequency doubles as the clock-ratio chooser when the clock is Host tempo or Notes (research brief, section 4): the Detail panel says so.

### 2.1 What the grid forced (differences from the original)

1. **Vertical squeeze.** The hardware's controls span 44 mm (10.7 units at the horizontal scale) above jacks and outputs that take another 50 mm. Here the controls get rows 0 to 11 and the outputs rows 11 to 17. Order and grouping are the hardware's; vertical distances are not.
2. **Ramp mode sits level with the big knobs** (popup centre y 5, knob centres y 5). On the hardware the Ramp button is 5.25 mm (1.3 units) below the knob centres. Moving the popup down one row would put Smoothness level with Slope and Shift, losing its raised position, which is the more visible feature. Kept Smoothness raised.
3. **All knobs one size.** Frequency and Shape are large knobs on the hardware. Only `knob_size` 1 in a 5 x 4 cell is tested, and two 6 x 5 knobs do not fit above the arrows. If a probe shows a larger knob style that still fits 5 x 4, use it for items 10 and 11.
4. **Buttons become popups.** Each hardware button cycles a mode and shows it with a coloured LED and a row of symbols; here a popup shows the mode as text, with the symbols beside it (items 3, 6, 8) once the image probe passes. The LEDs are not drawn: the popup text and the symbols carry the state.
5. **Labels shortened.** Hardware words FREQUENCY, SMOOTHNESS and SHIFT/LEVEL become Freq, Smooth and Shift (one grid unit per character rule; 5-unit knob cells). Range, Output and Ramp have no word on the hardware (only symbols); the titles are ours, because every control has a label here.
6. **Outputs 2 x 2, not one row.** Four 5 x 3 arrows with their labels need 32 units in a row; two rows of two is the minimum. The hardware's output row sits to the right of the Trig and Clock jacks; those jacks are Detail selectors here, so the arrows use the full width in reading order (1 2 / 3 4), the family's standard arrow placement.
7. **Range has two settings, not three.** High (audio) range is out (decision in force), so the Range symbol strip has two cells, not three.

### Edge table (Main)

Right edge = x + w, bottom edge = y + h. Limits: right <= 17, bottom <= 17, arrows >= 5 x 3.

| # | Right | Bottom | Check |
|---|---|---|---|
| 1 | 5 | 1 | ok |
| 2 | 5 | 3 | ok |
| 3 | 7 | 2 | ok |
| 4 | 17 | 1 | ok |
| 5 | 17 | 3 | ok |
| 6 | 12 | 2 | ok |
| 7 | 11 | 3 | ok |
| 8 | 10 | 4 | ok |
| 9 | 11 | 6 | ok |
| 10 | 6 | 7 | ok |
| 11 | 16 | 7 | ok |
| 12 | 5 | 11 | ok |
| 13 | 11 | 10 | ok |
| 14 | 17 | 11 | ok |
| 15 | 5 | 14 | arrow 5 x 3 ok |
| 16 | 8 | 14 | ok |
| 17 | 14 | 14 | arrow 5 x 3 ok |
| 18 | 17 | 14 | ok |
| 19 | 5 | 17 | arrow 5 x 3 ok |
| 20 | 8 | 17 | ok |
| 21 | 14 | 17 | arrow 5 x 3 ok |
| 22 | 17 | 17 | ok |

Overlap check, every pair that shares rows (pairs not listed share no rows or no columns):

| Pair | Rows | Columns | Result |
|---|---|---|---|
| 2 Range popup / 3 Range symbols | 1-3 / 1-2 | 0-5 / 5-7 | touch at x 5 |
| 3 Range symbols / 6 Output symbols | 1-2 | 5-7 / 9-12 | gap 7-9 |
| 6 Output symbols / 5 Output popup | 1-2 / 1-3 | 9-12 / 12-17 | touch at x 12 |
| 7 Ramp title / 3, 6 symbols | 2-3 / 1-2 | | touch at y 2 |
| 7 Ramp title / 2 and 5 popups | 2-3 / 1-3 | 6-11 / 0-5, 12-17 | gaps 5-6 and 11-12 |
| 8 Ramp symbols / 10 Freq, 11 Shape | 3-4 / 3-7 | 7-10 / 1-6, 11-16 | gaps 6-7 and 10-11 |
| 9 Ramp popup / 10 Freq, 11 Shape | 4-6 / 3-7 | 6-11 / 1-6, 11-16 | touch at x 6 and x 11 |
| 9 Ramp popup / 13 Smooth | 4-6 / 6-10 | 6-11 | touch at y 6 |
| 10 Freq / 2 Range popup | 3-7 / 1-3 | | touch at y 3 |
| 11 Shape / 5 Output popup | 3-7 / 1-3 | | touch at y 3 |
| 13 Smooth / 10 Freq, 11 Shape | 6-7 / 3-7 | 6-11 / 1-6, 11-16 | touch at x 6 and x 11 |
| 12 Slope / 10 Freq | 7-11 / 3-7 | | touch at y 7 |
| 14 Shift / 11 Shape | 7-11 / 3-7 | | touch at y 7 |
| 12 Slope, 13 Smooth, 14 Shift | 7-10 | 0-5 / 6-11 / 12-17 | gaps 5-6 and 11-12 |
| knobs 12, 14 / arrows 15, 17, labels 16, 18 | 7-11 / 11-14 | | touch at y 11 |
| arrow row items 15-18, 19-22 | 11-14, 14-17 | 0-5, 5-8, 9-14, 14-17 | touch at x 5 and 14, gap 8-9 |

### 2.2 Output arrows

Unchanged from rev 1 and the family standard: arrows at (0, 11), (9, 11), (0, 14), (9, 14), labels 1 to 4 in 3 x 3 cells to the right. The hardware's digit glyphs on the output plate are not used (ui-design.md D2: lettering is out).

## 3. Panel symbols (ui-design.md D2)

Andy (2026-12-18): copy the original's panel symbols; they are intrinsic to the idea. Source: `tides2.ai` only (CC-BY-SA 3.0), never the manual picture or product photo. Inventory read from the drawing's print layer (`local/panel_marks.py`, a throwaway reader; nothing extracted):

| Id | Group | Drawing position (bounding box, mm, x y w h) | Relative to its control | λ Ebb placement |
|---|---|---|---|---|
| R1, R2, R3 | Range: low, medium, high | three 3.1 mm coloured discs at x 16.8, 20.8, 24.8, y 14.6 (pictogram knocked out of each disc) | in a row right of button A and its LED, on the button's centre line | R1, R2 in item 3 (5, 1, 2, 1); R3 dropped (no High range) |
| O1, O2, O3 | Output mode: Amplitude, Slope/Phase, Frequency (LED off = Gates, manual section H) | three 3.1 mm discs at x 42.8, 46.8, 50.8, y 14.6 | in a row left of the output LED and button B | item 6 (9, 1, 3, 1); Gates has no symbol, as on the hardware |
| M1, M2, M3 | Ramp mode: AD, Looping, AR | three 3.1 mm discs at x 29.9, 33.8, 37.8, y 26.9 | in a row above the ramp LED and button C | item 8 (7, 3, 3, 1) |
| K1 to K7 | Shape scale | seven grey pictograms about 2.8 x 1.7 mm; centres offset from the Shape knob centre by (0, -11.5), (-9.3, -6.9), (+9.4, -6.8), (-11.5, +1.1), (+11.3, +1.2), (-7.9, +8.5), (+7.7, +8.6) mm | a ring around Shape, from the left end of travel to the right | pending: see below |
| L1 to L3 | Slope scale | three pictograms; offsets from Slope centre (0, -9.2), (-7.1, +6.7), (+7.0, +6.7) mm | top, left end, right end | pending |
| S1 to S3 | Smoothness scale | three pictograms; offsets from Smoothness centre (0, -9.1), (-6.9, +7.0), (+6.9, +6.9) mm | top, left end, right end | pending |

Not symbols, and not taken (logo, name and lettering stay out): the wordmark and logo, the faint emblem at the top centre (x 33.2, y 16.9, 4.3 x 5.0 mm), the wave band across the top (y 8.5 to 10.4), the output digits knocked out of the grey output plate (x 23.7, y 102.4), all control words (outlined lettering), and the dotted guide lines. Frequency and Shift have no scale pictograms on the hardware.

Knob scale pictograms (K, L, S) need room around a knob that a 5 x 4 cell does not have. Two ways, both waiting on the image probe:

- (a) one image item per knob, the same rectangle as the knob, drawn under it, with the pictograms at the cell edges. Needs: overlapping items allowed, the knob drawn on top, and the knob still taking the mouse.
- (b) if overlap is refused: the Shape ring only, as a 1-unit strip in the free cells beside Shape (x 16, y 3 to 7 and the top row), which loses the ring shape. I would rather leave the knob pictograms off the Main panel than squeeze them; a legend of all symbols on the Detail panel (below y 15, family rule) is the fallback.

### 3.1 How to get the symbols out of tides2.ai (proposal, not done)

The drawing is a PDF-compatible file with one compressed content stream; layers are `impression` (print, marked `/MC0`) and `decoupe` (cut, `/MC1`). All text is outlined, so every symbol is a filled path. A standard-library Python script in the style of `tools/panel_holes.py` would:

1. Decompress the stream, follow `q`/`Q`/`cm` to keep the transform, and collect each filled path (`m l c v y h re` then `f`/`f*`) in the `impression` layer.
2. Select the paths whose bounding box lies in a named box from the table above (one box per symbol id).
3. Write each as an SVG path (`d` string), y flipped, translated to its own box, no colour (Bitwig applies the colour index). For the disc symbols (R, O, M) keep only the inner subpath, the pictogram, not the disc, so it reads on Bitwig's panel without the hardware LED colours; the fill rule must be checked per symbol (the discs use non-zero fill).
4. Put the files in `lambda-tides2/symbols/` with a `README.md` stating CC-BY-SA 3.0 and the attribution, and an SVG comment in each file saying the same.

Claude owns `tools/`; I propose the script there (`tools/panel_symbols.py`) or under `lambda-tides2/tools/`.

## 4. Detail panel (35 x 53)

Unchanged by rev 2. Opened from the Main panel. Known-good size; content in the top left.

| # | Control | Kind | Label | x | y | w | h | Colour |
|---|---|---|---|---|---|---|---|---|
| D1 | Clock title | label | Clock | 1 | 1 | 10 | 1 | 6 |
| D2 | Clock source | selector | (Free, Host tempo, Notes) | 1 | 2 | 12 | 2 | 6 |
| D3 | Base title | label | Base | 14 | 1 | 10 | 1 | 6 |
| D4 | Tempo base | selector | (Beat, Bar, 1/16) | 14 | 2 | 12 | 2 | 6 |
| D5 | Gate title | label | Gate | 1 | 5 | 10 | 1 | 6 |
| D6 | Gate source | selector | (Off, Notes) | 1 | 6 | 12 | 2 | 6 |
| D7 | Names title | label | Names | 1 | 9 | 10 | 1 | 6 |
| D8 | Output 1 name | text field | Out1 | 1 | 10 | 10 | 2 | 6 |
| D9 | Output 2 name | text field | Out2 | 12 | 10 | 10 | 2 | 6 |
| D10 | Output 3 name | text field | Out3 | 1 | 12 | 10 | 2 | 6 |
| D11 | Output 4 name | text field | Out4 | 12 | 12 | 10 | 2 | 6 |

Defaults: Clock Free; Gate Notes; Base Beat (research brief, open question 4: recommended). The tempo base is a recommendation Andy has not decided; it can be dropped without moving anything else. Name defaults Out1 to Out4 are one word of 4 characters (PANEL019: 10 or fewer).

Edge table (Detail): limits right <= 35, bottom <= 53.

| # | Right | Bottom | | # | Right | Bottom |
|---|---|---|---|---|---|---|
| D1 | 11 | 2 | | D7 | 11 | 10 |
| D2 | 13 | 4 | | D8 | 11 | 12 |
| D3 | 24 | 2 | | D9 | 22 | 12 |
| D4 | 26 | 4 | | D10 | 11 | 14 |
| D5 | 11 | 6 | | D11 | 22 | 14 |
| D6 | 13 | 8 | | | | |

No overlap: D1/D3 share row 1-2 with x ranges 1-11 and 14-24; D2/D4 row 2-4, x 1-13 and 14-26; D5 and D6 rows 5-8; D7 row 9-10; name fields rows 10-12 and 12-14 in two columns (1-11 and 12-22). Every right edge is 26 or less (limit 35), every bottom edge 14 or less (limit 53).

## 5. Can a Bitwig panel show the symbols? (open; probe needed)

What is known, from the blueprint's document codec field names (`bitwig-devices-blueprint/tools/document_codec/src/names.rs`) and its authoring guide, not from any Bitwig file:

| Route | Evidence | Status |
|---|---|---|
| **Image panel item** (class 1719, `image_panel_item`) with fields `filename#6258`, `svg_data#6259`, `color#6521`, `scale#6767`, `opacity#6768` | codec names.rs lines 58, 328-333 | Exists in the document format. Not built by us or by Polarity's published devices as far as seen. Whether `svg_data` takes an inline SVG string, which SVG subset, whether `color` tints it with a port colour index, and whether a modulator Main panel accepts it: **unconfirmed** |
| **Icon on a popup entry** (`icon#9823` per enum item) and **toggle icon** (`icon_name#6239`) | blueprint `hybrid_controls.py` line 100 sets it empty; codec names.rs | Exists. Probably names Bitwig's built-in icon set; the names are not documented, and finding them would mean looking inside Bitwig, which we do not do. Custom symbols through these: **unlikely, unconfirmed** |
| **SkSL drawing** (shader panel, fed by an `f32<4>` Nitro output) | blueprint AUTHORING.md "Shader panel"; Blueprint Gain | Works in an audio device on Windows 6.1.x. In a modulator: untested. Symbols would be drawn as code (distance functions), not paths, so it is a redraw, heavier, and costs a DSP output. It could light the current mode's symbol. Last resort |
| **Text glyphs** (Unicode look-alikes in a label) | none | Only approximations, not the original symbols, and font coverage is unknown. Not recommended |

Probe proposed for Claude (`lambda-probe/image`, throwaway, Bitwig 6.1.10 via Patchbay): one modulator whose Main panel holds

1. an `image_panel_item` 3 x 1 at (0, 0) with `svg_data` = a small hand-written SVG (three triangles, our own drawing, not an upstream symbol), `color` 6;
2. the same at (0, 2) with `color` 0, to see whether colour tints it;
3. the same SVG in an image item 5 x 4 at (6, 4) with a knob 5 x 4 at the same rectangle (overlap test: which is on top, does the knob still turn);
4. one mapping arrow (5 x 3) so the device is valid.

Andy reports: does it load; what shows in each item (shape, colour, size, cropped or scaled); does the overlapping knob draw on top and turn. The probe uses no upstream symbol, so it can run before the symbols are extracted.

## 6. What to look at when Andy loads it

1. Does the Main panel show all items, with no arrow clipped, and are the four arrows in reading order with labels 1 to 4 beside them?
2. Does the arrangement read like the original: Range top left, Output top right, Ramp in the middle between Freq and Shape, Smooth a little higher than Slope and Shift?
3. Do the knob titles (Freq, Shape, Slope, Smooth, Shift) fit in a 5 x 4 knob? Say which one, if any, looks cramped.
4. Do the three selectors show their value in 5 x 2 and read well?
5. Is there a way to open the Detail panel? Are Clock, Gate, Base and the four names where the table says?
6. Open probes: text width per grid unit, a larger knob style in 5 x 4, the image item (section 5).

## 7. Not decided here

- Colour: everything is index 6 until the colour probe.
- Whether arrow labels can change with the output mode (untested). Until then labels are 1 to 4.
- Where the knob scale pictograms go: waits on the image probe (section 3).
