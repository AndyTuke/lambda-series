# UI reference images (private study only)

Reference pictures of the original front panels, kept in `local/reference/<module>/` (git-ignored). They are for reading the layout and the grouping of controls only. Never commit them, never copy them into a device, doc or release, never trace or recolour them. Logged by Victor.

Site check before download: the manufacturer's documentation site (pichenettes.github.io) has no robots.txt (404) and shows no terms or licence on the manual or module pages (`none stated`). The documentation repo has no licence file (GitHub reports none). So: public, no restriction against automated access found, but no licence either: study only. Downloads were single files, fetched one at a time with `curl`, no crawling.

| Date | Module | Page URL | File URL | Terms as stated | Local file | SHA-256 | Used for |
|---|---|---|---|---|---|---|---|
| 2026-12-18 | tides2 | https://pichenettes.github.io/mutable-instruments-documentation/modules/tides_2018/manual/ | https://pichenettes.github.io/mutable-instruments-documentation/modules/tides_2018/images/manual.png (PNG, 356x539, 229 KB) | none stated | `local/reference/tides2/manual-panel.png` | 823d4ae68d03f9659c6aeb74e3cadcb837bdb5abf8e62cd076a572f3e3e29eac | Manual panel diagram with letters A to H. Confirmed which control sits where: A range (top left), B output mode (top right), C ramp mode (centre), D Frequency, E Shape, F Slope, G Smoothness, H Shift/Level; the row of five attenuverters, the 12 jacks and the four outputs with LEDs |
| 2026-12-18 | tides2 | https://pichenettes.github.io/mutable-instruments-documentation/modules/tides_2018/ | https://pichenettes.github.io/mutable-instruments-documentation/modules/tides_2018/images/front_small.jpg (JPEG, 186x340, 25 KB) | none stated | `local/reference/tides2/front_small.jpg` | 9180cb3e9135d2b4250c5558fc1d0ef2a662f1e14f46ec2250ef94298700dddb | Small photo of the panel; not needed beyond the diagram (not opened) |

The control positions in millimetres come from the upstream panel drawing in `third_party/eurorack/tides2/hardware_design/panel/tides2.ai`, read with a copy of `tools/panel_holes.py` (see the note in docs/ui/lambda-ebb.md).
