#!/usr/bin/env python3
"""Builds Probe Big Window (Andy: "can the pop out window size be bigger by default?").

A grid panel does not scale (Probe Resize Grid), so a bigger window means a bigger layout. Two
questions: (1) does a 60 x 100 window open whole (90 rows is the most tested)? (2) how big does
each of the four native knob sizes (knob_size 0 to 3, the preflight's range) draw, and does a
knob grow with its rect? Each knob sits in a grey outline of its rect, labelled with its size.
The bottom line of text sits on rows 95 to 98: it should show, with the plate's edge below it."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

NS, PX, v = panel.NS, panel.PX, modulator_build.v


def extend(body, main, items, pending, control, core, **_):
    window = panel.Window(body, pending, 60, 100)
    window.plate(core, 4)
    window.text((2, 1, 56, 4), "BIG WINDOW 60 x 100", size_px=9)

    def outlined(rect, size, label):
        x, y, w, h = rect
        window.image(f'<svg {NS} viewBox="0 0 {w * PX} {h * PX}"><rect x="1" y="1" width="{w * PX - 2}" '
                     f'height="{h * PX - 2}" fill="none" stroke="#55575C" stroke-width="1"/></svg>', rect)
        knob = window.knob(control, rect)
        knob["fields"]["knob_size#6223"] = v("Byte", size)
        window.text((x, y + h, w, 3), label, panel.DIM, 6)

    # The four sizes, each in the same 16 x 14 rect.
    for size, (x, y) in enumerate(((4, 8), (32, 8), (4, 30), (32, 30))):
        outlined((x, y, 16, 14), size, f"size {size}, 16 x 14")
    # Size 1 in λ Ebb's rect (11 x 9) and in a 22 x 19 rect: does it grow with the rect?
    outlined((4, 54, 11, 9), 1, "size 1, 11 x 9")
    outlined((30, 54, 22, 19), 1, "size 1, 22 x 19")
    # Size 3 in λ Ebb's small rect (9 x 8): does it fit or get cut?
    outlined((4, 76, 9, 8), 3, "size 3, 9x8")
    window.text((2, 95, 56, 3), "BOTTOM: rows 95-98", size_px=7)
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    modulator_build.main(HERE, 4, extend=extend, extra_outputs=1)
