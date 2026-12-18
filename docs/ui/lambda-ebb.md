# λ Ebb: layout spec

Owner: Victor. 2026-12-18. Device display name: `λ Ebb` (Greek lambda, space, Ebb). A mono modulator with four outputs, ported from the Tides 2 firmware (folder `lambda-tides2`); panel text carries function words only. Rules: [docs/ui-design.md](../ui-design.md). What each control does: [docs/research/tides2.md](../research/tides2.md).

Decisions in force: Low and Medium ranges only; Free mode idles until a gate arrives; Gate source defaults to Notes; Clock source has Free, Host tempo, Notes; mono; four output arrows from one core; outputs 0 to 1 (AD, AR), -1 to +1 (Looping), gates 0 or 1. The hardware's CV jacks and attenuverters are not carried (Bitwig modulates the knob itself).

## 1. Hardware control positions (private study)

From `third_party/eurorack/tides2/hardware_design/panel/tides2.ai`, panel 70.8 x 128.5 mm, x and y from the top-left. `tools/panel_holes.py` as committed finds no holes in this drawing: it tests the stroke red as "cyan below 0.1" and this drawing's red has cyan 0.163 (CMYK 0.163, 1, 0.917, 0.066). A copy with the limit raised to 0.2 (kept in `local/panel_holes_loose.py`, not a repo file) gives the list below. Fix proposed for Claude: change `stroke[1][0] < 0.1` to `< 0.2` in `tools/panel_holes.py`. Roles identified from the manual's panel diagram (letters A to H, see docs/ui-references.md).

| Hardware control | Centre (mm) | Hole (mm) | Grid centre (x/70.8x17, y/128.5x17, for ordering only) |
|---|---|---|---|
| A Range button | 7.43, 16.15 | 5.2 | 1.8, 2.1 |
| B Output mode button | 63.32, 16.15 | 5.2 | 15.2, 2.1 |
| C Ramp mode button | 35.38, 38.70 | 5.2 | 8.5, 5.1 |
| D Frequency (large) | 16.32, 33.45 | 7.5 | 3.9, 4.4 |
| E Shape (large) | 54.42, 33.45 | 7.5 | 13.1, 4.4 |
| F Slope | 11.58, 60.60 | 7.5 | 2.8, 8.0 |
| G Smoothness | 35.38, 55.55 | 7.5 | 8.5, 7.3 |
| H Shift/Level | 59.17, 60.60 | 7.5 | 14.2, 8.0 |
| Five attenuverters | y 80.60 | 6.8 | not carried |
| 12 jacks (rows y 96.5, 111.1) | | 6.5 | not carried; trigger and clock become the Detail selectors |
| Outputs 1 to 4 | x 29.68, 41.12, 52.57, 64.02 at y 111.10, LEDs y 104.75 | 6.5 | bottom row; becomes four arrows |

Grouping kept on the Main panel: Range top left, Output mode top right, Ramp mode centre between the two large knobs, Frequency left and Shape right, then Slope left, Smoothness centre, Shift right, outputs at the bottom. The vertical order is the hardware's; the distances are squeezed.

## 2. Main panel (17 x 17)

Colour index 6 on everything (the only index tested; see ui-design.md section 5). Knobs: `knob_size` 1, `knob_style` 3, title drawn in the knob. Selector entries in brackets.

| # | Control | Kind | Label | x | y | w | h | Colour |
|---|---|---|---|---|---|---|---|---|
| 1 | Range title | label | Range | 0 | 0 | 5 | 1 | 6 |
| 2 | Range | selector | (Low, Medium) | 0 | 1 | 5 | 2 | 6 |
| 3 | Output title | label | Output | 12 | 0 | 5 | 1 | 6 |
| 4 | Output mode | selector | (Gates, Amplitude, Slope, Frequency) | 12 | 1 | 5 | 2 | 6 |
| 5 | Frequency | knob | Freq | 0 | 3 | 5 | 4 | 6 |
| 6 | Shape | knob | Shape | 12 | 3 | 5 | 4 | 6 |
| 7 | Ramp title | label | Ramp | 6 | 3 | 5 | 1 | 6 |
| 8 | Ramp mode | selector | (AD, Looping, AR) | 6 | 4 | 5 | 2 | 6 |
| 9 | Slope | knob | Slope | 0 | 7 | 5 | 4 | 6 |
| 10 | Smoothness | knob | Smooth | 6 | 7 | 5 | 4 | 6 |
| 11 | Shift | knob | Shift | 12 | 7 | 5 | 4 | 6 |
| 12 | Output 1 | arrow | | 0 | 11 | 5 | 3 | 6 |
| 13 | Output 1 label | label | 1 | 5 | 11 | 3 | 3 | 6 |
| 14 | Output 2 | arrow | | 9 | 11 | 5 | 3 | 6 |
| 15 | Output 2 label | label | 2 | 14 | 11 | 3 | 3 | 6 |
| 16 | Output 3 | arrow | | 0 | 14 | 5 | 3 | 6 |
| 17 | Output 3 label | label | 3 | 5 | 14 | 3 | 3 | 6 |
| 18 | Output 4 | arrow | | 9 | 14 | 5 | 3 | 6 |
| 19 | Output 4 label | label | 4 | 14 | 14 | 3 | 3 | 6 |

Output-mode entry names: the hardware modes are Gates, Amplitude, Slope/Phase and Frequency; the entry for the third is written "Slope" to fit 5 units. Frequency doubles as the clock-ratio chooser when the clock is Host tempo or Notes (research brief, section 4): the Detail panel says so.

### Edge table (Main)

Right edge = x + w, bottom edge = y + h. Limits: right <= 17, bottom <= 17, arrows >= 5 x 3.

| # | Right | Bottom | Check |
|---|---|---|---|
| 1 | 5 | 1 | ok |
| 2 | 5 | 3 | ok |
| 3 | 17 | 1 | ok |
| 4 | 17 | 3 | ok |
| 5 | 5 | 7 | ok |
| 6 | 17 | 7 | ok |
| 7 | 11 | 4 | ok |
| 8 | 11 | 6 | ok |
| 9 | 5 | 11 | ok |
| 10 | 11 | 11 | ok |
| 11 | 17 | 11 | ok |
| 12 | 5 | 14 | arrow 5 x 3 ok |
| 13 | 8 | 14 | ok |
| 14 | 14 | 14 | arrow 5 x 3 ok |
| 15 | 17 | 14 | ok |
| 16 | 5 | 17 | arrow 5 x 3 ok |
| 17 | 8 | 17 | ok |
| 18 | 14 | 17 | arrow 5 x 3 ok |
| 19 | 17 | 17 | ok |

No overlaps, by column bands. Columns 0 to 5 (left): rows 0-1 label, 1-3 Range, 3-7 Frequency, 7-11 Slope, 11-14 arrow 1, 14-17 arrow 3: each starts where the last ends. Columns 6 to 11 (middle): label 3-4, Ramp 4-6, gap 6-7, Smoothness 7-11; arrow-row items 12 and 16 end at x 5 and labels 13 and 17 end at x 8, so the middle band meets them only in rows 11 to 17 where the label cells (x 5-8) and arrows 14 and 18 (x 9-14) are separate (8 < 9). Columns 12 to 17 (right): label 0-1, Output 1-3, Shape 3-7, Shift 7-11, labels 15 and 19 at x 14-17 from y 11 to 17; arrows 14 and 18 end at x 14. Items 14 and 15 and 18 and 19 touch at x = 14, not overlap. The 1-unit gap in the top centre (x 5-6, 11-12) separates Ramp from the knobs.

## 3. Detail panel (35 x 53)

Opened from the Main panel. Known-good size; content in the top left.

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

Defaults: Clock Free; Gate Notes; Base Beat (research brief, open question 4: recommended). The tempo base is a recommendation Andy has not decided; it can be dropped without moving anything else.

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

## 4. What to look at when Andy loads it

1. Does the Main panel show all 19 items, with no arrow clipped, and are the four arrows in reading order with labels 1 to 4 beside them?
2. Do the knob titles (Freq, Shape, Slope, Smooth, Shift) fit in a 5 x 4 knob? If not, say which one and whether the knob or the title looks cramped.
3. Do the three selectors (Range, Output, Ramp) show their current value in 5 x 2 and read well? Is a two-unit-high popup tall enough?
4. Is there a way to open the Detail panel? Are Clock, Gate, Base and the four names where the table says?
5. Does the whole thing look balanced, or does the lower half (arrows) feel heavy against the knobs?
6. Open question for a probe: the text width per grid unit, and the lowest knob size. Say if any label is cut.

## 5. Not decided here

- Colour: everything is index 6. A one-colour panel is the baseline; the colour probe in ui-design.md decides whether role colours are possible.
- Whether arrow labels can change with the output mode (untested). Until then labels are 1 to 4.
