#!/usr/bin/env python3
"""Builds Probe LED Click (Andy: "an LED which you click on, and the graphic beneath", as on the
clones): round LED buttons whose ring lights in the setting's colour, the legend printed in the
same colours. Buttons 1 and 2 draw the LED over a popup (does the click reach the popup, and does
one click step?); button 3 draws it under a plain-text popup, so the name shows in the ring.
Below: popups 3, 2 and 6 alone, for reference."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

NS, PX, COLOURS = panel.NS, panel.PX, panel.SETTING_COLOURS


def extend(body, main, items, pending, control, core, **_):
    mode = panel.choice("MODE", "Mode", ("AD", "Loop", "AR"))
    body["fields"]["child_components#173"]["value"].insert(0, {"Object": mode})
    window = panel.Window(body, pending, 48, 60)
    window.plate(core, 4)

    def ring(rect):
        _, _, w, h = rect
        c, r = w * PX / 2, w * PX * 0.36
        vb = f'viewBox="0 0 {w * PX} {h * PX}"'
        window.image(f'<svg {NS} {vb}><circle cx="{c}" cy="{c}" r="{r}" fill="#26272b" stroke="#55575C" '
                     f'stroke-width="3"/></svg>', rect)
        for i, colour in enumerate(COLOURS):
            lit = window.image(f'<svg {NS} {vb}><circle cx="{c}" cy="{c}" r="{r + 2}" fill="none" '
                               f'stroke="{colour}" stroke-opacity="0.3" stroke-width="5"/><circle cx="{c}" '
                               f'cy="{c}" r="{r}" fill="#26272b" stroke="{colour}" stroke-width="3"/></svg>', rect)
            window.shown_when(lit, f"MODE == {i}", i == 0)

    legend = [("AD", COLOURS[0]), ("LOOP", COLOURS[1]), ("AR", COLOURS[2])]
    window.text((4, 1, 40, 4), "CLICK THE LED", size_px=9)
    for n, x in enumerate((2, 18, 34)):
        window.text((x - 1, 6, 14, 4), legend)
        rect = (x + 1, 10, 10, 10)
        if n < 2:
            window.popup(mode, rect, 3 if n == 0 else 2)   # under the LED
            ring(rect)
        else:
            ring(rect)
            window.popup(mode, rect, 3)                    # over the LED: its name shows in the ring
        window.text((x - 1, 21, 14, 3), ("LED over popup 3", "LED over popup 2", "name in ring")[n],
                    panel.DIM, 5)
    window.text((2, 27, 44, 3), "Reference: does ONE click step?", size_px=7)
    for x, style in ((2, 3), (18, 2), (33, 6)):
        window.popup(mode, (x, 31, 13, 3), style)
    window.text((2, 34, 44, 3), [("popup 3", panel.DIM), ("popup 2", panel.DIM), ("stepper", panel.DIM)], size_px=6)
    window.knob(control, (20, 50, 8, 6))
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    modulator_build.main(HERE, 4, extend=extend, extra_outputs=1)
