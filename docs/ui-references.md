# UI reference images (private study only)

Reference pictures of the original front panels, kept in `local/reference/<module>/` (git-ignored). They are for reading the layout and the grouping of controls only. Never commit them, never copy them into a device, doc or release, never trace or recolour them. Logged by Victor.

Site check before download: the manufacturer's documentation site (pichenettes.github.io) has no robots.txt (404) and shows no terms or licence on the manual or module pages (`none stated`). The documentation repo has no licence file (GitHub reports none). So: public, no restriction against automated access found, but no licence either: study only. Downloads were single files, fetched one at a time with `curl`, no crawling.

| Date | Module | Page URL | File URL | Terms as stated | Local file | SHA-256 | Used for |
|---|---|---|---|---|---|---|---|
| 2026-12-18 | tides2 | https://pichenettes.github.io/mutable-instruments-documentation/modules/tides_2018/manual/ | https://pichenettes.github.io/mutable-instruments-documentation/modules/tides_2018/images/manual.png (PNG, 356x539, 229 KB) | none stated | `local/reference/tides2/manual-panel.png` | 823d4ae68d03f9659c6aeb74e3cadcb837bdb5abf8e62cd076a572f3e3e29eac | Manual panel diagram with letters A to H. Confirmed which control sits where: A range (top left), B output mode (top right), C ramp mode (centre), D Frequency, E Shape, F Slope, G Smoothness, H Shift/Level; the row of five attenuverters, the 12 jacks and the four outputs with LEDs |
| 2026-12-18 | tides2 | https://pichenettes.github.io/mutable-instruments-documentation/modules/tides_2018/ | https://pichenettes.github.io/mutable-instruments-documentation/modules/tides_2018/images/front_small.jpg (JPEG, 186x340, 25 KB) | none stated | `local/reference/tides2/front_small.jpg` | 9180cb3e9135d2b4250c5558fc1d0ef2a662f1e14f46ec2250ef94298700dddb | Small photo of the panel; not needed beyond the diagram (not opened) |

The control positions in millimetres come from the upstream panel drawing in `third_party/eurorack/tides2/hardware_design/panel/tides2.ai`, read with a copy of `tools/panel_holes.py` (see the note in docs/ui/lambda-ebb.md).

### How the tides2 images were used (2026-12-18, layout rev 2)

- Andy decided the λ Ebb Main panel copies the original's knob and button arrangement (docs/ui-design.md, D1). The positions in the spec still come from the drawing's hole list, not from these images. `manual-panel.png` was looked at only to name each hole (letters A to H) and to tell which group of pictograms belongs to which control, and to read the manual's note that the output-mode LED is off in Gates mode. Nothing was measured, traced or copied from it.
- Andy decided the panel symbols are copied (D2). Their source is the CC-BY-SA 3.0 drawing `tides2.ai` only; the symbol inventory in docs/ui/lambda-ebb.md section 3 was read from the drawing's print layer with a throwaway reader (`local/panel_marks.py`, prints bounding boxes, writes no file). The manual picture and the photo have no licence and are never a source for any symbol.
- `front_small.jpg` is still unopened and not needed.
