# λ Ebb: layout spec

Owner: Victor. 2026-12-18, rev 3. Device display name: `λ Ebb` (Greek lambda, space, Ebb). A mono modulator with four outputs, ported from the Tides 2 firmware (folder `lambda-tides2`); panel text carries function words only. Rules: [docs/ui-design.md](../ui-design.md) (decisions D1, D2, D3 in section 9). What each control does: [docs/research/tides2.md](../research/tides2.md).

Revisions: rev 1 squeezed the front panel into Main; rev 2 copied the original's knob layout (D1) and added the symbols (D2); **rev 3** (D3): Andy loaded rev 2 (commit 9e8d4fd) and the 17 x 17 Main panel turned out to be the collapsed modulator slot, about 50 x 60 pixels, where all 19 items overlapped. Main now holds only the four arrows; the whole front panel moves to the expanded Detail panel at Key Quantizer's proven sizes.

Decisions in force: Low and Medium ranges only; Free mode idles until a gate arrives; Gate source defaults to Notes; Clock source (Free, Host tempo, Notes) comes later; mono; four output arrows from one core; outputs 0 to 1 (AD, AR), -1 to +1 (Looping), gates 0 or 1. CV jacks and attenuverters are not drawn: the user maps a Bitwig modulation arrow onto the knob (Andy). The four outputs are the four arrows.

## 1. Build tables

These two tables are all the builder needs. Colour index 6 on everything. Knobs `knob_size` 1, `knob_style` 3, title drawn in the knob. "Reserved" rows are not built now; they only keep their cells free.

### 1.1 Main panel (17 x 17, the collapsed slot)

| # | Item | Kind | x | y | w | h | Text |
|---|---|---|---|---|---|---|---|
| M1 | Output 1 label | label | 0 | 0 | 8 | 3 | 1 |
| M2 | Output 2 label | label | 9 | 0 | 8 | 3 | 2 |
| M3 | Output 1 | arrow | 0 | 3 | 8 | 5 | |
| M4 | Output 2 | arrow | 9 | 3 | 8 | 5 | |
| M5 | Output 3 label | label | 0 | 9 | 8 | 3 | 3 |
| M6 | Output 4 label | label | 9 | 9 | 8 | 3 | 4 |
| M7 | Output 3 | arrow | 0 | 12 | 8 | 5 | |
| M8 | Output 4 | arrow | 9 | 12 | 8 | 5 | |

If Andy finds the labels unreadable or crowding the arrows, drop M1, M2, M5, M6 and make the arrows 8 x 8 at (0, 0), (9, 0), (0, 9), (9, 9).

```
x  0         1
   01234567890123456
0  11111111.22222222   labels 1 2
3  AAAAAAAA.BBBBBBBB   arrows 1 2 (rows 3-7)
8  .................
9  33333333.44444444   labels 3 4
12 CCCCCCCC.DDDDDDDD   arrows 3 4 (rows 12-16)
```

### 1.2 Detail panel (35 x 53, the expanded panel)

| # | Item | Kind | x | y | w | h | Text / entries |
|---|---|---|---|---|---|---|---|
| 1 | Range title | label | 0 | 0 | 12 | 3 | Range |
| 2 | Output title | label | 23 | 0 | 12 | 3 | Output |
| 3 | Range | popup | 0 | 3 | 12 | 3 | Low, Medium |
| 4 | Range symbols | reserved | 12 | 3 | 5 | 3 | (R1, R2) |
| 5 | Output symbols | reserved | 18 | 3 | 5 | 3 | (O1, O2, O3) |
| 6 | Output mode | popup | 23 | 3 | 12 | 3 | Gates, Amplitude, Slope/Phase, Frequency |
| 7 | Frequency | knob (large) | 0 | 6 | 11 | 9 | title "Frequency" |
| 8 | Ramp title | label | 11 | 6 | 13 | 3 | Ramp |
| 9 | Ramp symbols | reserved | 11 | 9 | 13 | 3 | (M1, M2, M3) |
| 10 | Ramp mode | popup | 11 | 12 | 13 | 3 | AD, Looping, AR |
| 11 | Shape | knob (large) | 24 | 6 | 11 | 9 | title "Shape" |
| 12 | Smoothness | knob | 13 | 15 | 9 | 8 | title "Smooth" |
| 13 | Slope | knob | 1 | 17 | 9 | 8 | title "Slope" |
| 14 | Shift | knob | 25 | 17 | 9 | 8 | title "Shift" |
| 15 | Gate title | label | 0 | 26 | 12 | 3 | Gate |
| 16 | Gate source | popup | 0 | 29 | 12 | 3 | Off, Notes (default Notes) |
| 17 | Clock title | reserved | 13 | 26 | 12 | 3 | (Clock) |
| 18 | Clock source | reserved | 13 | 29 | 12 | 3 | (Free, Host tempo, Notes) |
| 19 | Base title | reserved | 13 | 32 | 12 | 3 | (Base) |
| 20 | Tempo base | reserved | 13 | 35 | 12 | 3 | (Beat, Bar, 1/16) |
| 21 | Names title | label | 0 | 39 | 12 | 3 | Names |
| 22 | Output 1 name | text field | 0 | 42 | 17 | 3 | Out1 |
| 23 | Output 2 name | text field | 18 | 42 | 17 | 3 | Out2 |
| 24 | Output 3 name | text field | 0 | 45 | 17 | 3 | Out3 |
| 25 | Output 4 name | text field | 18 | 45 | 17 | 3 | Out4 |
| 26 | Symbol legend | reserved | 0 | 49 | 35 | 4 | (knob scale pictograms, fallback) |

Knob titles fit their cells at one unit per character: Frequency 9 in 11, Shape 5 in 11, Smooth 6 in 9, Slope 5 in 9, Shift 5 in 9. Popup entries: the longest, Slope/Phase and Host tempo, are 11 and 10 characters in 12 or 13. Name defaults are one word of 4 characters (PANEL019). No arrows on Detail: whether one output's arrow can appear on both panels is untested.

```
x  0         1         2         3
   01234567890123456789012345678901234
0  RRRRRRRRRRRR...........OOOOOOOOOOOO   titles Range, Output
3  rrrrrrrrrrrrsssss.sssssoooooooooooo   popups, symbol cells
6  FFFFFFFFFFFtttttttttttttSSSSSSSSSSS   Frequency, Ramp title, Shape
9  FFFFFFFFFFFsssssssssssssSSSSSSSSSSS   Ramp symbols
12 FFFFFFFFFFFmmmmmmmmmmmmmSSSSSSSSSSS   Ramp popup
15 .............GGGGGGGGG.............   Smoothness (rows 15-22)
17 .LLLLLLLLL...GGGGGGGGG...HHHHHHHHH.   Slope, Shift (rows 17-24)
25 ...................................
26 gggggggggggg.cccccccccccc..........   Gate / Clock (reserved)
32 .............bbbbbbbbbbbb..........   Base (reserved)
39 nnnnnnnnnnnn.......................   Names title
42 11111111111111111.22222222222222222   names 1 2
45 33333333333333333.44444444444444444   names 3 4
49 ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~   symbol legend (reserved, rows 49-52)
```

The setup band (items 15 to 25) is the family block of ui-design.md section 3 with its top row b = 26. Free for device-specific additions: x 26 to 35, rows 26 to 38.

### 1.3 Edge tables

Right = x + w, bottom = y + h. Main limits 17 and 17; Detail limits 35 and 53; arrows at least 5 x 3 (all four are 8 x 5).

| # | Right | Bottom | | # | Right | Bottom |
|---|---|---|---|---|---|---|
| M1 | 8 | 3 | | M5 | 8 | 12 |
| M2 | 17 | 3 | | M6 | 17 | 12 |
| M3 | 8 | 8 | | M7 | 8 | 17 |
| M4 | 17 | 8 | | M8 | 17 | 17 |

| # | Right | Bottom | | # | Right | Bottom | | # | Right | Bottom |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 12 | 3 | | 10 | 24 | 15 | | 19 | 25 | 35 |
| 2 | 35 | 3 | | 11 | 35 | 15 | | 20 | 25 | 38 |
| 3 | 12 | 6 | | 12 | 22 | 23 | | 21 | 12 | 42 |
| 4 | 17 | 6 | | 13 | 10 | 25 | | 22 | 17 | 45 |
| 5 | 23 | 6 | | 14 | 34 | 25 | | 23 | 35 | 45 |
| 6 | 35 | 6 | | 15 | 12 | 29 | | 24 | 17 | 48 |
| 7 | 11 | 15 | | 16 | 12 | 32 | | 25 | 35 | 48 |
| 8 | 24 | 9 | | 17 | 25 | 29 | | 26 | 35 | 53 |
| 9 | 24 | 12 | | 18 | 25 | 32 | | | | |

Overlap: checked pairwise for every item by a throwaway script (`local/ebb3/check.py`, prints "ok"); the pictures above are its output. Pairs that touch (share an edge, no shared cell):

| Pair | Edge |
|---|---|
| M3/M1, M4/M2, M7/M5, M8/M6 | y 3 and y 12 (label above its arrow) |
| 3 Range popup / 4 Range symbols; 5 Output symbols / 6 Output popup | x 12, x 23 |
| 1, 2 titles / 3, 6 popups | y 3 |
| 3, 4, 5, 6 / 7, 8, 11 | y 6 |
| 7 Frequency / 8, 9, 10 Ramp column; 8, 9, 10 / 11 Shape | x 11, x 24 |
| 8 / 9 / 10 (Ramp column) | y 9, y 12 |
| 10 Ramp popup / 12 Smoothness | y 15 |
| 15/16, 17/18/19/20, 21/22, 22/24, 23/25 | y 29, 29/32/35, 42, 45 |

Gaps of at least one unit: 4/5 (x 17-18), Smoothness to Slope and Shift (x 10-13, 22-25), Frequency and Shape to Slope and Shift (y 15-17), knobs to the setup band (y 25-26), Gate to Clock (x 12-13), name columns (x 17-18), names to legend (y 48-49).

## 2. Hardware positions and how close the Detail panel gets

From `third_party/eurorack/tides2/hardware_design/panel/tides2.ai` (CC-BY-SA 3.0), panel 70.8 x 128.5 mm. `tools/panel_holes.py` as committed finds no holes in this drawing (its red test wants cyan below 0.1; this drawing's red has cyan 0.163); a copy with the limit at 0.2 (`local/panel_holes_loose.py`) gives the list. Fix proposed for Claude: `stroke[1][0] < 0.1` to `< 0.2` in `tools/panel_holes.py`.

Scale: x 0.494 units per mm (35 / 70.8), y 0.412 units per mm (53 / 128.5).

| Hardware control | Centre (mm) | Scaled centre | λ Ebb centre | Note |
|---|---|---|---|---|
| A Range button | 7.43, 16.15 | 3.7, 6.7 | 6.0, 4.5 (popup) | popup 12 wide from the left edge |
| B Output mode button | 63.32, 16.15 | 31.3, 6.7 | 29.0, 4.5 | mirror of A |
| C Ramp mode button | 35.38, 38.70 | 17.5, 15.9 | 17.5, 13.5 | centre line exact |
| D Frequency (large) | 16.32, 33.45 | 8.1, 13.8 | 5.5, 10.5 | pushed out 2.6 (see below) |
| E Shape (large) | 54.42, 33.45 | 26.9, 13.8 | 29.5, 10.5 | mirror of D |
| F Slope | 11.58, 60.60 | 5.7, 25.0 | 5.5, 21.0 | |
| G Smoothness | 35.38, 55.55 | 17.5, 22.9 | 17.5, 19.0 | centre line exact |
| H Shift/Level | 59.17, 60.60 | 29.2, 25.0 | 29.5, 21.0 | |
| Attenuverters, CV jacks | y 80 to 111 | | not drawn | D1 |
| Trig, Clock jacks | x 6.75, 18.2 at y 111.1 | bottom left | Gate, Clock popups | setup band, bottom left as on the hardware |
| Outputs 1 to 4 | x 29.7 to 64.0, y 111.1 | | arrows on Main; names on Detail rows 42-48 | |

Everything sits about 3 to 4 units higher than the scaled position because the hardware's top 16 mm (mounting holes, wordmark, wave band) is not drawn. Relative distances held: Frequency to Slope 10.5 down (hardware 11.2); Smoothness 2 above Slope and Shift (hardware 2.1); Range and Output to the big knobs 6 (hardware 7.1); left-right symmetry exact about x 17.5.

### 2.1 What the grid and minimum sizes forced

1. **Frequency and Shape pushed outwards by 2.6 units each.** At their scaled positions the gap between two 11-wide knobs is 8 units, and the Ramp popup must be at least 12 wide. They now sit at the panel edges with the Ramp column (13 wide, for exact symmetry) between them, touching both.
2. **Ramp popup 2.4 units higher than scaled**, close to the knob centres (13.5 vs 10.5; hardware 2.1 below centre, here 3). Its title and symbol cell sit above it, as the hardware's symbols and LED sit above the button.
3. **Range and Output popups** centred 2.3 units inwards from the buttons, because a popup 12 wide from the edge cannot centre on a button 3.7 units in. Their symbol cells sit inboard of them, as on the hardware.
4. **Large knobs 11 x 9, small 9 x 8** (Key Quantizer's sizes). Whether a larger knob graphic can be drawn in a cell is untested.
5. **Smoothness shown as "Smooth"** (10 characters in a 9-wide knob). Shift/Level shown as "Shift".
6. **Buttons and LEDs became popups** showing the mode as text; the symbol cells wait for the image probe.

## 3. Panel symbols (ui-design.md D2)

Andy (2026-12-18): copy the original's panel symbols; they are intrinsic to the idea. Source: `tides2.ai` only (CC-BY-SA 3.0), never the manual picture or product photo. Inventory read from the drawing's print layer (`local/panel_marks.py`, a throwaway reader; nothing extracted):

| Id | Group | Drawing position (bounding box, mm, x y w h) | Relative to its control | λ Ebb placement (Detail) |
|---|---|---|---|---|
| R1, R2, R3 | Range: low, medium, high | three 3.1 mm coloured discs at x 16.8, 20.8, 24.8, y 14.6 (pictogram knocked out of each disc) | in a row right of button A and its LED, on the button's centre line | R1, R2 in item 4 (12, 3, 5, 3); R3 dropped (no High range) |
| O1, O2, O3 | Output mode: Amplitude, Slope/Phase, Frequency (LED off = Gates, manual section H) | three 3.1 mm discs at x 42.8, 46.8, 50.8, y 14.6 | in a row left of the output LED and button B | item 5 (18, 3, 5, 3); Gates has no symbol, as on the hardware |
| M1, M2, M3 | Ramp mode: AD, Looping, AR | three 3.1 mm discs at x 29.9, 33.8, 37.8, y 26.9 | in a row above the ramp LED and button C | item 9 (11, 9, 13, 3) |
| K1 to K7 | Shape scale | seven grey pictograms about 2.8 x 1.7 mm; centres offset from the Shape knob centre by (0, -11.5), (-9.3, -6.9), (+9.4, -6.8), (-11.5, +1.1), (+11.3, +1.2), (-7.9, +8.5), (+7.7, +8.6) mm | a ring around Shape, from the left end of travel to the right | see below |
| L1 to L3 | Slope scale | three pictograms; offsets from Slope centre (0, -9.2), (-7.1, +6.7), (+7.0, +6.7) mm | top, left end, right end | see below |
| S1 to S3 | Smoothness scale | three pictograms; offsets from Smoothness centre (0, -9.1), (-6.9, +7.0), (+6.9, +6.9) mm | top, left end, right end | see below |

Not symbols, and not taken (logo, name and lettering stay out): the wordmark and logo, the faint emblem at the top centre (x 33.2, y 16.9, 4.3 x 5.0 mm), the wave band across the top (y 8.5 to 10.4), the output digits knocked out of the grey output plate (x 23.7, y 102.4), all control words (outlined lettering), and the dotted guide lines. Frequency and Shift have no scale pictograms on the hardware.

Knob scale pictograms (K, L, S): (a) one image item per knob, the same rectangle as the knob, drawn under it, pictograms at the cell edges, if the probe shows overlap works with the knob on top and still turning; (b) otherwise a legend in the reserved strip, item 26 (0, 49, 35, 4).

### 3.1 How to get the symbols out of tides2.ai (proposal, not done)

The drawing is a PDF-compatible file with one compressed content stream; layers are `impression` (print, marked `/MC0`) and `decoupe` (cut, `/MC1`). All text is outlined, so every symbol is a filled path. A standard-library Python script in the style of `tools/panel_holes.py` would:

1. Decompress the stream, follow `q`/`Q`/`cm` to keep the transform, and collect each filled path (`m l c v y h re` then `f`/`f*`) in the `impression` layer.
2. Select the paths whose bounding box lies in a named box from the table above (one box per symbol id).
3. Write each as an SVG path (`d` string), y flipped, translated to its own box, no colour (Bitwig applies the colour index). For the disc symbols (R, O, M) keep only the inner subpath, the pictogram, not the disc; check the fill rule per symbol (the discs use non-zero fill).
4. Put the files in `lambda-tides2/symbols/` with a `README.md` stating CC-BY-SA 3.0 and the attribution, and an SVG comment in each file saying the same.

Claude owns `tools/`; I propose the script there (`tools/panel_symbols.py`) or under `lambda-tides2/tools/`.

## 4. Can a Bitwig panel show the symbols? (open; probe needed)

What is known, from the blueprint's document codec field names (`bitwig-devices-blueprint/tools/document_codec/src/names.rs`) and its authoring guide, not from any Bitwig file:

| Route | Evidence | Status |
|---|---|---|
| **Image panel item** (class 1719, `image_panel_item`) with fields `filename#6258`, `svg_data#6259`, `color#6521`, `scale#6767`, `opacity#6768` | codec names.rs lines 58, 328-333 | Exists in the document format. Whether `svg_data` takes an inline SVG string, which SVG subset, whether `color` tints it, and whether a modulator panel accepts it: **unconfirmed** |
| **Icon on a popup entry** (`icon#9823`) and **toggle icon** (`icon_name#6239`) | blueprint `hybrid_controls.py` line 100 sets it empty; codec names.rs | Probably names Bitwig's built-in icons; the names are undocumented and we do not look inside Bitwig. **Unlikely, unconfirmed** |
| **SkSL drawing** fed by an `f32<4>` Nitro output | blueprint AUTHORING.md "Shader panel" | Works in an audio device; untested in a modulator. A redraw in code, costs a DSP output. Last resort |
| **Text glyphs** (Unicode look-alikes) | none | Approximations only. Not recommended |

Probe proposed for Claude (`lambda-probe/image`, throwaway): a modulator with one 8 x 5 arrow on Main and a Detail panel 35 x 53 holding

1. an `image_panel_item` 13 x 3 at (0, 0) with `svg_data` = a small hand-written SVG (three triangles, our own drawing), `color` 6;
2. the same at (0, 4) with `color` 0, to see whether colour tints it;
3. the same SVG in an image item 9 x 8 at (0, 8) with a 9 x 8 knob at the same rectangle (overlap: which is on top, does the knob still turn).

Andy reports: does it load; what shows in each item (shape, colour, size, cropped or scaled); does the knob draw on top and turn.

## 5. What to look at when Andy loads it

1. Collapsed: four arrows in a 2 x 2 grid, each easy to grab. Are the numbers 1 to 4 readable? If not, say so and they go (arrows become 8 x 8).
2. Expanded (Bitwig's expand arrow): does the panel read like the original? Range top left, Output top right, Frequency and Shape at the sides with Ramp between, Smooth in the middle a little above Slope and Shift.
3. Do the knob titles (Frequency, Shape, Smooth, Slope, Shift) and popup values (Slope/Phase, Amplitude) fit without cutting?
4. Gate popup bottom left, four name fields below it.
5. Does mapping an arrow still work from the collapsed slot, and does it survive expand and collapse?

## 6. Not decided here

- Colour: everything is index 6 until the colour probe.
- Whether arrow labels can follow the output mode (untested). Until then labels are 1 to 4.
- Clock and Base popups: cells reserved, built when the clock work lands.
