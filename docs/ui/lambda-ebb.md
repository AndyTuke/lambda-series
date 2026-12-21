# λ Ebb: layout spec

## Rev 22 (2026-12-21): a symmetric layout

- Andy: Frequency and Shape were not placed equally (Shape's scale marks pushed it right and Ramp left); keep a clear symmetry. layout.json rev 11 mirrors the upper panel about the centre line, x = 30: Range, Frequency and Slope in a column at x = 11; Output, Shape and Shift at x = 49; Ramp and Smoothness on the centre line. Shape's scale marks are all 4 x 2 on both sides. The hardware's offsets are given up for the symmetry.

## Rev 21 (2026-12-21): the note readout moves to the bottom right

- Andy: "move it down to the bottom right on the level with the Sync/Notes button". The note value is now its own drawing, `readout.sksl`, in `note_readout` [34, 91, 25, 6] (layout.json rev 10, kind `readout`), right-aligned, transparent around the text, fed by the core's `curve_state` (x = the note index). The curve display no longer prints it.

## Rev 20 (2026-12-21): a bigger window

- The window is 60 x 100 (was 48 x 80): every rect and text size in layout.json (rev 9) scaled by 1.25, rounded to whole units. Andy asked for a bigger window by default; Probe Big Window showed a grid panel cannot zoom, 100 rows open whole, and knobs grow only through `knob_size`.
- Knobs: Frequency and Shape `knob_size` 2 (about 10 units) in 14 x 11 rects; Slope, Smoothness and Shift `knob_size` 0 (about 8) in 11 x 10. Until rev 19 all five were size 1 (about 6), the smallest.
- Layout items may carry `knob_size`; the layout check refuses a rect smaller than its knob.

## Rev 19 (2026-12-21): Range legends, note readout

- **Range legends:** the hardware's "1/8" and "2" discs are replaced by λ's own symbols (`lambda-core/symbols`, AGPLv3, same disc size): an eighth note on green (synced) and a sine wave on amber (free). layout.json rev 8: `range_low` and `range_medium` take `"source": "lambda-core"` and a `colour` for the disc.
- **Note readout:** in the synced range the display prints the note value ("8 BARS" ... "1/4" ... "1/32T") at its top left, in the Range green, on a dark backing. The core sends the note index in `curve_state.x` (it was the level, always 1); `curve.sksl` draws it in a 3 x 5 pixel font. Nothing shows in the free range. The Frequency knob's own readout still shows semitones.
- **Bigger window:** done in rev 20.

## Rev 18 (2026-12-21): Andy's changes from the hardware

- **Range:** Low (green) is tempo-synced; Frequency steps through 21 note values from 8 bars (left) to 1/32T (right), with 1/4 at the centre, dotted and triplet values in length order. Medium (amber) is free speed. The printed range symbols were replaced in rev 19.
- **Gate:** Sync (green) or Notes (amber). The LED is always lit, and a colour key ("Sync", "Notes") sits to its right. Sync runs on its own and, in the synced range while the transport plays, follows the song position.
- **Display:** the central waveform at full level; the four light bars show the outputs.
- **Output Amplitude:** Shift sweeps from all output 1 (left) to all output 4 (right), crossfading between neighbours.

## Rev 5 (2026-12-19): the front window as `layout.json`

The layout now lives in [lambda-tides2/device/layout.json](../../lambda-tides2/device/layout.json), checked by `lambda-tides2/device/check_layout.py` (no shared cells, all inside, text fits). That file is the source of truth for the window; the tables in rev 4 below are history.

**What changed and why**
- **No background SVG** (Bitwig draws an SVG at its viewBox size, unscaled, centred). The plate is the build's shader; every legend, disc and scale mark is its own item in its own rect. Rev 4 sections 1.3 (background SVG), 1.2's layer 1 and the dim/lit symbol layers, and 2.3 (key captions) are **superseded**.
- **No key rows.** Each mode is: legend, its **LED** (3 x 3, ring lit in the current setting's disc colour, unlit for Gates) beside the legend, the printed **discs** (4 x 4, the hardware's colour code) under them, and a **stepper** (◀ name ▶) under the discs. The same block for Range, Output and Ramp.
- **Nothing overlaps at all**, scale marks included: marks are 3 x 2 and sit outside their knob's rect. Shape's seven go up the left side (1 to 3), across the top (4) and down the right side (5 to 7), in the knob's travel; Slope's and Smoothness's three go left-low, top, right-low.
- **Legends** are SVG text, 8 px, sentence case, `#C8C8C8`. Family rule: one legend size per window.
- **Display**: the curve 36 x 20 and four output bars 9 x 20, where the CV jacks were.
- Window **48 x 80** (the hardware proportions no longer matter, so the empty rows went).
- **Claude's changes at build time (2026-12-19), for a 1-unit margin at the window edge** (now a checker rule): the stepper allowance for ◀ ▶ is 4 units, not 6, so Range's stepper is (1, 9, 16, 3) and Output's (21, 9, 26, 3); the Slope knob, its three marks and its legend moved one unit right. The offline preview (`lambda-tides2/device/preview.py`) draws the window as Bitwig places things, for checking before a load.

**Departures from the hardware arrangement (all forced by stepper widths)**
1. The Range (18) and Output (28) steppers share one row and need 46 of 48 units, so they run to the window's left and right edges, with a 2-unit gap between them. Everything else keeps a 1-unit margin.
2. The Ramp stepper (20) does not fit between the big knobs (18 free), so it sits under them, between the Frequency and Shape legends; the Ramp legend, LED and discs stay between the knobs. Frequency moved out to x 1 to make room.
3. The Ramp discs sit level with the knobs' lower half (hardware: upper half), to keep one row of air above the stepper.

**Character map** (`check_layout.py` output; letters are items, `.` is empty)
```
    012345678901234567890123456789012345678901234567
  1 ....AAAAAAA.BBB.............EEEEEEEE.FFF........   Range + LED | Output + LED
  4 .....CCCC.DDDD.............GGGG.HHHH.IIII.......   discs (rows 4-7)
  9 kkkkkkkkkkkkkkkkkk..llllllllllllllllllllllllllll   Range, Output steppers (rows 9-11)
 13 .....................................MMM........   Shape mark 4
 15 ..............................LLL...........NNN.   Shape marks 3, 5
 16 .mmmmmmmmmmm..................LLLnnnnnnnnnnnNNN.   Frequency, Shape (rows 16-24)
 18 .mmmmmmmmmmm......QQQQQ.RRR......nnnnnnnnnnn....   Ramp + LED
 19 .mmmmmmmmmmm......QQQQQ.RRR...KKKnnnnnnnnnnnOOO.   Shape marks 2, 6
 21 .mmmmmmmmmmm...SSSS.TTTT.UUUU....nnnnnnnnnnn....   Ramp discs (rows 21-24)
 23 .mmmmmmmmmmm...SSSS.TTTT.UUUU.JJJnnnnnnnnnnnPPP.   Shape marks 1, 7
 25 .VVVVVVVVVVV.......................WWWWWWW......   Frequency, Shape legends
 26 .VVVVVVVVVVV.oooooooooooooooooooo..WWWWWWW......   Ramp stepper (rows 26-28)
 30 .......................XXX......................   Smoothness mark 2
 33 ......bbb...........ppppppppp...................   Slope mark 2, Smoothness (rows 33-40)
 36 ...qqqqqqqqq........ppppppppp.......rrrrrrrrr...   Slope, Shift (rows 36-43)
 38 ...qqqqqqqqq.....YYYpppppppppZZZ....rrrrrrrrr...   Smoothness marks 1, 3
 41 cccqqqqqqqqqddd...aaaaaaaaaaaaa.....rrrrrrrrr...   Slope marks 1, 3; Smoothness legend
 44 ....eeeeeee..........................fffffff....   Slope, Shift legends
 48 .gggggggggggggggggggggggggggggggggggg.hhhhhhhhh.   curve | output bars (rows 48-67)
 69 .iiiii............jjjjjjjjj.....................   Gate, Outputs legends
 72 .ssssssssssssss...tttttttttttttt.uuuuuuuuuuuuuu.   Gate popup | names 1, 2
 76 ..................vvvvvvvvvvvvvv.wwwwwwwwwwwwww.   names 3, 4
```
Row 79 is the bottom margin. Every Bitwig control has at least one empty row or column between it and any other item, except where a legend touches the edge of its own knob (Frequency, Shape, Slope, Shift) and where the scale marks touch the sides of their knob's rect. In both cases the round knob leaves visible space inside its rect.

**Andy: look at**
1. That no control, mark or legend touches another, and that the knobs' circles clear the side marks.
2. Whether the 8 px legends and the 4 x 4 discs ("1/8", "2" and the pictograms) are readable, and whether the 3 x 2 scale marks read as a scale.
3. That the Range and Output steppers are not clipped at the window edges.
4. That each LED shows its disc's colour as you step through the settings (unlit for Gates).
5. That the curve fills its box and the dot rides it.

---

*Rev 4 follows. Superseded by rev 5 where they conflict: the background SVG (1.3), the window table and picture (1.2), the key rows and captions (2.1 key rows, 2.3), and the edge tables (1.7).*

Owner: Victor. 2026-12-18, rev 4. Device display name: `λ Ebb` (Greek lambda, space, Ebb). A mono modulator with four outputs, ported from the Tides 2 firmware (folder `lambda-tides2`); panel text carries function words only. Rules: [docs/ui-design.md](../ui-design.md) (decisions D1 to D8 in section 9). What each control does: [docs/research/tides2.md](../research/tides2.md). Platform facts: [docs/nitro-notes.md](../nitro-notes.md), "Panel items in a modulator's Detail panel", "Animated display in a modulator", "Bitwig only resolves an ObjectRef...".

Revisions: rev 1 squeezed the front panel into Main; rev 2 copied the original's knob layout (D1) and added the symbols (D2); rev 3 (D3) moved the front panel to the expanded Detail panel. **Rev 4** answers Andy's review of rev 3 and his plan of 2026-12-18:

1. **"Still some overlap."** Rev 3 ignored that Bitwig draws knob titles *below* the knob: Frequency's title ran into Slope, and the Slope and Shift titles ran into the Gate and Clock titles. In rev 4 every legend is printed in the background image at a checked position, and knobs have no Bitwig title (D8).
2. **Range, Ramp and Output shown as a graphic, as on the original.** Each mode is the original's row of symbols with the selected one lit, and a row of keys under it, as the hardware has its symbols and a button (D4).
3. **The slot holds only the four arrows and a ↗.** No expand arrow, no Detail panel. **The ↗ opens the whole front panel as a floating window**, portrait, in the original's proportions, built in layers: a printed background, the live display where the hardware has its CV jacks, the lit symbols, and Bitwig's controls on top (D5, D7, D8).

Decisions in force: Low and Medium ranges only; Free mode idles until a gate arrives; Gate source defaults to Notes; Clock source comes later; mono; four outputs from one core; outputs 0 to 1 (AD, AR), -1 to +1 (Looping), gates 0 or 1. CV jacks and attenuverters are not drawn (D1). Entry names of the mode choices stay as in `build.py`, because automation and the value pop-up show them.

**Confirmed live (Bitwig 6.1.10, Probes Lit, Image, Front Panel, Front Tall):**
- With no `detail_panel`, the slot has no expand arrow, and four 8 x 5 arrows plus a ↗ fit in it.
- A window opened by the ↗ can hold knobs, popups, button groups, lit symbols, SVG images and live drawings. Later items draw on top, including over a full-window drawing.
- Knobs in the window accept modulation, and the mapping survives save and reopen.
- A 48 x 90 window works.
- The window has a fixed size: resizing a grid panel only adds empty space, so the resizeable flags stay off.
- Images keep their own colours (colour, opacity and scale fields do nothing), and they scale to their rect.
- An image drawn before a knob shows behind it.

**Not yet known:** whether a click on an image reaches a control under it. So, per Claude, **every clickable control sits above every image, and no control covers an image that must be seen.**

## 1. Build tables

All rects are (x, y, w, h) in grid units, as in `LAYOUT` in `lambda-tides2/device/build.py`. Colour index 6 on every Bitwig-coloured control. Knobs `knob_size` 1, `knob_style` 3; large 11 x 9, small 9 x 8; **title empty** (the legend is printed).

New kinds for `LAYOUT` (proposal for Claude):
- `image`: image 1719, inline SVG.
- `display`: drawing surface 5517 with its own drawing component.
- `opener`: popup-panel button 1726, opening the window panel.
- `buttons`: button group 1712, horizontal, bound to a choice.
- `lit`: image 1719 with the lit SVG. It starts with `is_visible` False and gets a panel expression `<CHOICE_ID> == <index>` on attribute 6309, as in Probe Lit. The expressions go in the window panel's `expressions#6277`.

### 1.1 Main (17 x 17, the slot in the device chain)

| # | Item | Kind | x | y | w | h | Content |
|---|---|---|---|---|---|---|---|
| S1 | Output 1 | arrow | 0 | 0 | 8 | 5 | |
| S2 | Output 2 | arrow | 9 | 0 | 8 | 5 | |
| S3 | Output 3 | arrow | 0 | 6 | 8 | 5 | |
| S4 | Output 4 | arrow | 9 | 6 | 8 | 5 | |
| S5 | Front panel | opener | 0 | 12 | 6 | 5 | opens the `Front` window panel; owns it inline (first reference in read order) |

The ↗ draws in the top-left of its rect, so it sits at the slot's left edge one row under arrow 3. It is alone in the bottom rows: easy to find, with nothing beside it to mis-hit. The arrows are 8 x 5, in reading order 1 2 / 3 4. There are no number labels and no name fields (Andy: arrows and ↗ only). `detail_panel` is **not set**. The bottom right of the slot (x 6 to 16, rows 12 to 16) stays empty; a small live display could go there later.

```
x  0         1
   01234567890123456
0  AAAAAAAA.BBBBBBBB   arrows 1, 2 (rows 0-4)
6  CCCCCCCC.DDDDDDDD   arrows 3, 4 (rows 6-10)
12 ^^^^^^...........   ↗ at (0, 12)
```

### 1.2 The `Front` window, 48 x 87, in four layers

The original panel is 70.8 x 128.5 mm (`tides2.ai`). At **0.678 units per mm on both axes** that is 48 x 87, so the window has the module's exact proportions and a single scale. The 87 rows are under the tested 90.

Window panel fields:
- `name`: "Front"
- `width` 48, `height` 87
- resizeable flags: off

Panel list order: Main, whose S5 owns Front inline, then Front as an ObjectRef entry, as Probe Scope does for Big.

**Items in draw order (bottom first):**

| Layer | # | Item | Kind | x | y | w | h | Content |
|---|---|---|---|---|---|---|---|---|
| 1 | 1 | Panel | image | 0 | 0 | 48 | 87 | the background SVG (section 1.3) |
| 2 | 2 | Display | display | 0 | 50 | 48 | 20 | section 3 |
| 3 | 3.0, 3.1 | Range lit | lit | 6, 10 | 6 | 4 | 4 | R1, R2 (`RANGE_MODE == 0`, `== 1`) |
| 3 | 4.0 to 4.3 | Output lit | lit | 26, 30, 34, 38 | 6 | 4 | 4 | O0 to O3 (`OUTPUT_MODE == 0` to `3`) |
| 3 | 5.0 to 5.2 | Ramp lit | lit | 16, 20, 24 | 17 | 4 | 4 | M1 to M3 (`RAMP_MODE == 0` to `2`) |
| 4 | 6 | Range keys | buttons | 6 | 10 | 8 | 3 | `range_mode`, 2 entries |
| 4 | 7 | Output keys | buttons | 26 | 10 | 16 | 3 | `output_mode`, 4 entries |
| 4 | 8 | Ramp keys | buttons | 16 | 21 | 12 | 3 | `ramp_mode`, 3 entries |
| 4 | 9 | Frequency | knob (large) | 5 | 18 | 11 | 9 | no title |
| 4 | 10 | Shape | knob (large) | 32 | 18 | 11 | 9 | no title |
| 4 | 11 | Smoothness | knob | 20 | 34 | 9 | 8 | no title |
| 4 | 12 | Slope | knob | 3 | 37 | 9 | 8 | no title |
| 4 | 13 | Shift | knob | 36 | 37 | 9 | 8 | no title |
| 4 | 14 | Gate source | popup | 0 | 75 | 16 | 3 | Off, Notes (default Notes) |
| 4 | 15 | Clock source | reserved | 0 | 81 | 16 | 3 | (section 1.6) |
| 4 | 16 | Output 1 name | text field | 18 | 75 | 14 | 3 | Out1 |
| 4 | 17 | Output 2 name | text field | 33 | 75 | 15 | 3 | Out2 |
| 4 | 18 | Output 3 name | text field | 18 | 78 | 14 | 3 | Out3 |
| 4 | 19 | Output 4 name | text field | 33 | 78 | 15 | 3 | Out4 |

**Button groups:**
- Fields: `title` empty, `is_horizontal` True, `break_count` 0, `label_style` 0, `button_style` 0, `color` 6 (Probe Buttons values).
- Each group is exactly as wide as its symbol row (4 units per entry), so each key sits directly under its symbol, as the hardware's button sits by its symbols.
- The selected key is highlighted by Bitwig, and the lit symbol above it shows the same state.
- **Key captions:** Bitwig writes the entry name in each key, and 4 units is about 2 characters, so names will be cut ("..."). See section 2.3: probe P1b looks for a style without captions.

**Names:** the four fields go in the order of the slot's arrows, 1 2 / 3 4.

**Free rows:** these are margins, as on the hardware (whose top band holds a logo and a wave graphic that are not drawn):
- rows 0 to 2;
- rows 48 and 49;
- rows 70 and 71;
- rows 84 to 86.

```
x  0         1         2         3         4
   012345678901234567890123456789012345678901234567
3  ......tttttttt...............tttttttttt.........   printed Range, Output
6  ......oooooooo............oooooooooooooooo......   symbols (dim printed, lit on top), rows 6-9
10 ......########............################......   keys, rows 10-12
13 ....................................ppp.........   p: Shape scale pictograms (printed)
17 ................oooooooooooo..ppp.........ppp...   Ramp symbols, rows 17-20
18 .....FFFFFFFFFFFoooooooooooo..ppSSSSSSSSSSSpp...   Frequency, Shape (rows 18-26)
21 .....FFFFFFFFFFF############....SSSSSSSSSSS.....   Ramp keys, rows 21-23
24 .....FFFFFFFFFFF...tttttt...ppp.SSSSSSSSSSS.ppp.   printed Ramp
27 ....ttttttttttttt..............ppp.......ppp....   printed Frequency
28 ....ttttttttttttt..............ppptttttttppp....   printed Shape, between its end pictograms
30 .......................ppp........ttttttt.......   Smoothness top pictogram
33 ......ppp.......................................   Slope top pictogram
34 ....................SSSSSSSSS...................   Smoothness (rows 34-41)
37 ...SSSSSSSSS........SSSSSSSSS.......SSSSSSSSS...   Slope, Shift (rows 37-44)
41 ...SSSSSSSSS......ppSSSSSSSSSpp.....SSSSSSSSS...   Smoothness end pictograms
44 .ppSSSSSSSSSpp......................SSSSSSSSS...   Slope end pictograms
45 .ppptttttttppp...ttttttttttttttt.....ttttttt....   printed Slope, Smoothness, Shift (rows 45-47)
50 ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~   display, rows 50-69 (where the CV jacks were)
72 ttttttt...........ttttttttttt...................   printed Gate, Outputs
75 GGGGGGGGGGGGGGGG..NNNNNNNNNNNNNN.NNNNNNNNNNNNNNN   Gate popup | names 1, 2
78 tttttttt..........NNNNNNNNNNNNNN.NNNNNNNNNNNNNNN   printed Clock (when built) | names 3, 4
81 CCCCCCCCCCCCCCCC................................   Clock popup (reserved)
```

### 1.3 The background SVG (layer 1)

One SVG, `viewBox="0 0 48 87"`, so **SVG units are grid units** and every position below is the same number as the rects above. It scales to its 48 x 87 rect. Generated by the build, not hand-drawn. Content, bottom to top:

| Part | What | Where | Colour |
|---|---|---|---|
| Plate | one rect, the whole viewBox | 0, 0, 48, 87 | `#1E1F22` |
| Rules (our own) | 0.15-wide lines: one across at y 71 (above the setup rows); one down at x 17 from y 72 to 84 (between Gate/Clock and the outputs) | | `#3A3B3F` |
| Legends | text, centred at the x given, top of the 3-unit box at the y given (baseline at y + 2.4), font size 2.6 units | table below | `#C8C8C8` |
| Dim mode symbols | the 9 mode symbols, each 4 x 4 at its lit cell (section 1.2, layer 3), disc diameter 3.4, centred | R1, R2 at (6, 6), (10, 6); O0 to O3 at (26, 6) to (38, 6); M1 to M3 at (16, 17), (20, 17), (24, 17) | disc `#55575C`, pictogram knocked out |
| Scale pictograms | K1 to K7 (Shape), L1 to L3 (Slope), S1 to S3 (Smoothness), each at its hardware offset from its knob's centre, at 0.678 units per mm (about 1.9 units across, as on the hardware) | table below | `#8A8C92` |

**Legends printed in the SVG (none are Bitwig labels):**

| Text | Anchor | Centre x | Top y | Box (x to right, at 1.4 units per character) |
|---|---|---|---|---|
| Range | middle | 10.0 | 3 | 6.5 to 13.5 |
| Output | middle | 34.0 | 3 | 29.8 to 38.2 |
| Ramp | middle | 22.0 | 24 | 19.2 to 24.8 |
| Frequency | middle | 10.5 | 27 | 4.2 to 16.8 |
| Shape | middle | 37.5 | 28.5 | 34.0 to 41.0 (between pictograms K6 and K7) |
| Slope | middle | 7.5 | 45 | 4.0 to 11.0 (between L2 and L3) |
| Smoothness | middle | 24.5 | 45 | 17.5 to 31.5 (below S2 and S3) |
| Shift | middle | 40.5 | 45 | 37.0 to 44.0 |
| Gate | start | x 0.5 | 72 | 0.5 to 6.1 |
| Outputs | start | x 18.5 | 72 | 18.5 to 28.3 |
| Clock | start | x 0.5 | 78 | 0.5 to 7.5. **Only once the Clock popup is built** |

**Bitwig still draws (not printed):** the values. That means the popup's current entry, the name fields' text, the knobs' value pop-ups, and the button keys' own captions if any. Everything printed is fixed, so text in the SVG can never be cut off with "...". Its size is ours to choose.

**Text as outlines (recommendation):** whether Bitwig's SVG renderer draws `<text>`, and in which font, is untested. To make the panel identical on every machine, I recommend that the build turns each legend into paths, from a font under the SIL Open Font License, committed with its licence. Claude picks the font and the tool; a plain sans in sentence case suits the family. If Claude prefers `<text>`, P-T in section 5 tests it.

**Scale pictogram centres (units), from the hardware offsets:**

| Knob (centre) | Pictogram centres |
|---|---|
| Shape (37.5, 22.5) | K1 37.5, 14.7; K2 31.2, 17.8; K3 43.9, 17.9; K4 29.7, 23.2; K5 45.2, 23.3; K6 32.1, 28.3; K7 42.7, 28.3 |
| Slope (7.5, 41.0) | L1 7.5, 34.8; L2 2.7, 45.5; L3 12.2, 45.5 |
| Smoothness (24.5, 38.0) | S1 24.5, 31.8; S2 19.8, 42.7; S3 29.2, 42.7 |

Six pictograms (K2, K3, L2, L3, S2, S3) reach up to 0.8 unit into the corner of their knob's rect. The knob is drawn as a circle, so those corners are empty, and an image drawn before a knob shows behind it (confirmed). Andy checks that they are visible (section 6).

### 1.4 Against the hardware

Hardware centres from `tides2.ai`, scaled by 0.678 units per mm.

| Control | Hardware, scaled (x, y) | Rev 4 centre | Note |
|---|---|---|---|
| Range symbols, button | symbols 12.4 to 17.9, button 5.0; y 10.9 | symbols 10.0, 8.0; keys 10.0, 11.5 | symbols with the key row under them in place of the button beside them; the pair is 3 rows higher than the hardware's symbols, to clear Shape's top pictogram |
| Output symbols, button | symbols 30.1 to 35.5, button 42.9; y 10.9 | symbols 34.0, 8.0; keys 34.0, 11.5 | mirror of Range by the outer edges (6 and 42) |
| Ramp symbols | 24.0, 19.3 | 22.0, 19.0 | 2 left of the centre line, to clear Shape's left pictograms (K2, K4) |
| Ramp button | 24.0, 26.2 | keys 22.0, 22.5; printed "Ramp" at 22.0, 25.5 | |
| Frequency, Shape | 11.1 / 36.9, 22.7 | 10.5 / 37.5, 22.5 | 0.6 further out each |
| Smoothness | 24.0, 37.7 | 24.5, 38.0 | |
| Slope, Shift | 7.9 / 40.1, 41.1 | 7.5 / 40.5, 41.0 | |
| Scale pictograms | | exact offsets from their knobs | |
| Attenuverters, CV jacks | rows about 54 to 75 | display, rows 50 to 69 | not drawn (D1); the display takes their place |
| Trig, Clock jacks | 4.6 / 12.3, 75.3 | Gate, Clock, rows 72 to 83, left | stacked |
| Outputs 1 to 4 | 20.1 to 43.4, 75.3 | names, rows 72 to 80, right | 2 x 2, like the slot's arrows |

**Symmetry:**
- Exact for the knobs at the sides.
- Smoothness is 0.5 off the centre line, because an odd-width knob cannot centre on the integer grid.
- The Ramp row is 2 off the centre line (see the table).

### 1.5 Text

All legend text is printed (section 1.3), at 1.4 units per character. Bitwig draws no labels, so the 2-units-per-character budget for Bitwig text applies only to what Bitwig still writes:

| Bitwig text | Needs (2 per character, plus 3 for a popup's arrow) | Has |
|---|---|---|
| Notes, Off (Gate popup) | 13 | 16 |
| Out1 to Out4 (defaults; the user's names may be cut, which a text field allows) | 8 | 14, 15 |
| Key captions (entry names) | 6 to 22 | 4: **cut**, section 2.3 |

### 1.6 Clock and Base, when the clock work lands

The Clock popup is (0, 81, 16, 3), with "Clock" printed at (0.5, 78). The family's entry "Host tempo" needs about 23 units with the arrow, so it does not fit. Claude chooses one of two ways with the clock work:
- **(a)** fold Base into the Clock entries (Free, Notes, 1/16, 1/8, Beat, Bar), giving one popup;
- **(b)** put a Base popup at (18, 81, 16, 3), the free cell under the names.

I recommend (a).

### 1.7 Edge tables and overlap

Right = x + w, bottom = y + h. Main limits 17, 17; Front 48, 87. Arrows are at least 5 x 3 (all four are 8 x 5).

| # | Right | Bottom | | # | Right | Bottom |
|---|---|---|---|---|---|---|
| S1 | 8 | 5 | | S4 | 17 | 11 |
| S2 | 17 | 5 | | S5 | 6 | 17 |
| S3 | 8 | 11 | | | | |

| # | Right | Bottom | | # | Right | Bottom | | # | Right | Bottom |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 48 | 87 | | 6 | 14 | 13 | | 13 | 45 | 45 |
| 2 | 48 | 70 | | 7 | 42 | 13 | | 14 | 16 | 78 |
| 3.1 (last Range lit) | 14 | 10 | | 8 | 28 | 24 | | 15 | 16 | 84 |
| 4.3 (last Output lit) | 42 | 10 | | 9 | 16 | 27 | | 16, 18 | 32 | 78, 81 |
| 5.2 (last Ramp lit) | 28 | 21 | | 10 | 43 | 27 | | 17, 19 | 48 | 78, 81 |
| | | | | 11 | 29 | 42 | | | | |
| | | | | 12 | 12 | 45 | | | | |

Printed items: all inside 48 x 87. The largest right edge is K5 at 46.1, the largest bottom is "Clock" at 81.

Checked by a throwaway script (`local/ebb4/check.py`, which prints "Main ok" and "Window ok"; the picture above is its output):
1. controls do not overlap each other or the display;
2. no lit symbol is under a control;
3. no printed legend or dim symbol is under a control, except the six pictogram corners above;
4. no two printed items overlap;
5. no lit symbol covers a printed item other than its own dim symbol.

**Pairs that touch** (shared edge, no shared cell):
- each symbol row and its keys (y 10, y 21);
- Frequency and the Ramp symbols and keys (x 16);
- the printed legends against their knobs (Frequency at y 27, Slope, Smoothness and Shift at y 45);
- the Gate popup and the names (y 75); name rows (y 78).

**Gaps:**
- of at least one unit: the slot's arrows (x 8; rows 5 and 11);
- Ramp keys to Shape's left pictograms (0.75);
- everything to the display (rows 48, 49), and the display to the setup rows (70, 71).

## 2. Range, Ramp mode and Output mode: chosen and shown (D4)

### 2.1 Design

| Group | Entries, left to right | Symbols | Hardware |
|---|---|---|---|
| Range | Low, Medium | R1, R2 (R3 High dropped: no High range) | symbols right of the button at the left |
| Output | Gates, Amplitude, Slope/Phase, Frequency | O0, O1, O2, O3 | symbols left of the button at the right |
| Ramp | AD, Looping, AR | M1, M2, M3 | symbols between the big knobs, button below |

- **Shown:** each symbol is printed dim in the background. Over it, a lit copy is visible only while the choice has that value. This is the hardware's LED, as a lit symbol. The expressions use the choices' preset identifiers in `build.py`: `RANGE_MODE`, `RAMP_MODE`, `OUTPUT_MODE`.
- **Chosen:** a row of keys (button group) directly under the symbols, one key under each symbol. Click the key under the symbol you want. The value pop-up and automation show the entry names.
- **Gates:** the hardware shows Gates as "LED off", with no symbol. O0 is therefore the bare disc from the same drawing, with no pictogram, so the row has one symbol per entry.

### 2.2 How each symbol SVG is composed (colours baked in)

The dim copies are part of the background SVG. Each lit copy is its own SVG, `viewBox="0 0 4 4"` (grid units, matching its 4 x 4 cell):
- **Disc** from tides2.ai, diameter 3.4, centred, filled with the lit colour.
- **Pictogram** knocked out of the disc, as on the hardware: the drawing's own subpaths with the disc, even-odd fill. The background shows through the hole, so the lit disc sits exactly over the dim one. O0 has no pictogram.

Lit colour: **`#F0A030` (amber), pending Andy** (section 7). The display uses the same colour, so the family has one "active" colour.

### 2.3 Key captions (depends on a probe)

Bitwig writes each entry's name in its key. At 4 units per key that is about two characters, so "Medium" or "Slope/Phase" would be cut ("..."). In order of preference:

1. **P1b: a caption-free key.** Build one button group per `label_style` value (0 to 3) and per `button_style` value (0 to 3), and look for a style that draws plain keys with no text. Then the keys are blank pads under the symbols, like the hardware's button. **This is the design.**
2. **P1: click-through.** If a click on an image reaches the key under it, the keys can move under the symbols (one 4 x 4 key per symbol, symbols drawn over them). The key rows (rows 10 to 12, 21 to 23) are then free, and the rest of the panel stays as it is.
3. If neither works, the choice is Andy's: accept cut captions, or give the entries short names (Low/Med; Gate/Amp/Phase/Freq; AD/Loop/AR). Short names also change what automation shows.

## 3. The display (D5)

### 3.1 What it shows

Like Bitwig's Curves modulator: **one cycle of the current slope, drawn as a curve, with a bright dot riding it at the current phase**, and **four output lights**, one per output, standing for the hardware's output LEDs.

- **Curve:** the shaped slope for the current Ramp mode, Slope, Shape and Smoothness.
  - AD and AR are unipolar (baseline at the bottom); Looping is bipolar (centre line).
  - AD rises to the Slope breakpoint, then falls. Looping draws one cycle of the same.
  - AR rises, holds flat, then falls. The hold is drawn one third wide and stands for "while the gate is held".
- **Dot:** at the current phase on the curve. When idle (AD finished, or Free waiting for a gate), it rests at the end, dim.
- **Output lights (stage 2):** four vertical bars on the right of the display, 1 to 4 left to right, each with a centre line. A bar grows up for positive (amber) and down for negative (blue `#4AA3DF`). Gates show as full or empty.
- **It is a picture, not a measurement.**
  - The Shape morph comes from a downsampled copy of the core's own shape table, generated into the SkSL by the build, so the picture cannot drift from the DSP.
  - Smoothness below centre rounds the curve; above centre it folds it.
  - The curve shows output 1's shape. The lights show what all four outputs do in the current Output mode.

### 3.2 Layout inside the drawing (one shader, sized from `iResolution`)

The display is 48 x 20 units, about 144 x 60 px.
- **Areas:** the curve takes the left 75 %, with a faint frame and zero line `#333333`; the four lights take the right 25 %.
- **Background:** `#161616`. The shader paints its own background, a little darker than the plate, so the display reads as a screen set into the panel.
- **Curve:** the lit colour at 60 % opacity, 2 px wide. **Dot:** the lit colour, 5 px.
- **Margins:** 6 % all round.
- **No text:** a shader does not draw text.

The shader works from `iResolution` throughout, so the display's size can change without touching it.

### 3.3 The display outputs (the four lanes)

Written once per frame.

| Output | Lane 0 | Lane 1 | Lane 2 | Lane 3 |
|---|---|---|---|---|
| `display` (stage 1) | Ramp mode + position: integer part = Ramp mode (0 AD, 1 Looping, 2 AR); fraction = where the dot sits on the drawn curve, 0 to 0.999. For AR, attack maps to 0 to 1/3, hold to 0.5, release to 2/3 to 1 | Slope after modulation, 0 to 1 | Shape after modulation, 0 to 1 | Smoothness after modulation, 0 to 1; written as -1 - smoothness when idle (shader: idle = lane 3 < 0) |
| `display2` (stage 2) | Out 1 as sent to arrow 1, -1 to +1 | Out 2 | Out 3 | Out 4 |

Stage 1 uses the proven single input: the curve and the dot, with the light area left empty. Stage 2 adds the lights and needs a drawing that can read a second input (probe P3).

## 4. Panel symbols to extract (D2)

**Source:** `third_party/eurorack/tides2/hardware_design/panel/tides2.ai` only (CC-BY-SA 3.0), never a manual picture or a photo.

**Method** (as proposed in rev 3, in git history, its section 3.1):
- Take the filled paths of the `impression` layer inside each box.
- Write them as SVG paths, y flipped and translated to the box.
- Put the files in `lambda-tides2/symbols/`, with a README stating CC-BY-SA 3.0 and the attribution of D2.

The build then scales them into the background SVG and the lit SVGs. Boxes are 3.1 x 3.1 mm for the discs; x and y are each box's left and top, in mm from the panel's top-left.

| File stem | Meaning | Box (x, y), mm | Take | Used in |
|---|---|---|---|---|
| `range-low` | Range: Low | 16.8, 14.6 | disc and pictogram | background (dim), lit |
| `range-medium` | Range: Medium | 20.8, 14.6 | disc and pictogram | background, lit |
| `output-amplitude` | Output mode: Amplitude | 42.8, 14.6 | disc and pictogram | background, lit |
| `output-slope-phase` | Output mode: Slope/Phase | 46.8, 14.6 | disc and pictogram | background, lit |
| `output-frequency` | Output mode: Frequency | 50.8, 14.6 | disc and pictogram | background, lit |
| `output-gates` | Output mode: Gates (LED off) | any of the three output discs | disc subpath only | background, lit |
| `ramp-ad` | Ramp mode: AD | 29.9, 26.9 | disc and pictogram | background, lit |
| `ramp-looping` | Ramp mode: Looping | 33.8, 26.9 | disc and pictogram | background, lit |
| `ramp-ar` | Ramp mode: AR | 37.8, 26.9 | disc and pictogram | background, lit |
| `shape-1` to `shape-7` | Shape scale, left end of travel to right | about 2.8 x 1.7 mm each, centred at the Shape knob (54.42, 33.45) plus the offsets in rev 3's table: (0, -11.5), (-9.3, -6.9), (+9.4, -6.8), (-11.5, +1.1), (+11.3, +1.2), (-7.9, +8.5), (+7.7, +8.6) | the pictogram | background |
| `slope-1` to `slope-3` | Slope scale: top, left end, right end | Slope knob (11.58, 60.60) plus (0, -9.2), (-7.1, +6.7), (+7.0, +6.7) | the pictogram | background |
| `smoothness-1` to `smoothness-3` | Smoothness scale: top, left end, right end | Smoothness knob (35.38, 55.55) plus (0, -9.1), (-6.9, +7.0), (+6.9, +6.9) | the pictogram | background |

The ordering of K1 to K7 in rev 3's inventory follows the drawing, not travel order. Claude confirms the order when extracting; the background places each pictogram by its own offset, so the order affects only the file names.

`range-high` (24.8, 14.6) is not used.

**Not taken:** logo, wordmark, emblem, wave band, output digits, the hardware's lettering, and its dotted guide lines. Our legends are our own text, and our rules are our own lines.

## 5. Probes

| Id | Question | How | Blocks |
|---|---|---|---|
| P1b | Is there a button-group style without captions? | One 1712 group per `label_style` 0 to 3 and `button_style` 0 to 3, each 8 x 3 with 2 entries | Key look (section 2.3). **First** |
| P1 | Does a click on an image reach a control under it? | **No new build:** in Probe Buttons, click each triangle in row C and watch the popup | Alternative 2 in section 2.3 |
| P-T | Does Bitwig draw SVG `<text>`, and in what font? | An image with one `<text>` | Only if Claude does not turn text into outlines |
| P3 | Can a drawing read a second core output? | Wire `display2` to the drawing's second input connection (Probe Scope wires one of nine), and read it in SkSL by the name the blueprint's AUTHORING.md gives a second input. Otherwise, stack a second surface with a transparent background | Stage 2 lights only |
| P5 | (Later, optional) Does a knob draw bigger in a bigger rect, or with a larger `knob_size`? | Two knobs, 11 x 9 and 16 x 13, with `knob_size` 1 and 2 | A future, larger window only |

**Clean-up of probes, for Claude.**
- No longer needed by this spec: Probe Expand Window, Probe Resize Grid, Probe Resize Surface (rev 4 has no resizeable panel), and the rev 3 Detail layout in `build.py`.
- Keep until λ Ebb rev 4 builds: Probe Buttons (P1), and Probe Lit and Probe Front Tall as working references.

## 6. What to look at when Andy loads it

1. **Slot:** four arrows, easy to grab and map; the ↗ under them, easy to find; no expand arrow.
2. **↗:** opens a tall window titled λ Ebb. Does it read like the original?
   - Range top left and Output top right, each a row of symbols with keys under it.
   - The Ramp symbols between Frequency and Shape.
   - Smoothness in the middle, above Slope and Shift.
   - The moving curve where the jacks would be.
   - Gate bottom left, output names bottom right.
3. **Mode keys:** click each key. Does the mode change, and does the symbol above it light?
4. **Printed panel:** are all words readable, full and uncut? Are the small scale symbols around Shape, Slope and Smoothness visible, including those near the knobs' lower corners?
5. **Size:** is the window big enough to use? It cannot be resized; if it feels small, P5 is the next step.

## 7. Not decided here

- **Lit colour (Andy):** one amber for every lit symbol and for the display, or a colour per position like the hardware's LEDs.
- **Panel colour (Andy):** dark grey `#1E1F22` with light grey legends is proposed, as the family look for every λ device's window.
- **Short entry names:** only if probes P1b and P1 both fail (section 2.3).
- **Other open points:**
  - The colour index of Bitwig-drawn controls stays 6 until the colour probe.
  - Arrow labels that follow the output mode are untested.
  - Clock and Base: section 1.6.
