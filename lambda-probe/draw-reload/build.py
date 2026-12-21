#!/usr/bin/env python3
"""Builds Probe Draw Reload. λ Ebb rev 14 and 16 (Andy, 2026-12-21): after save and reload the
curve drawing draws nothing (no background, no frame, no rev 16 marker), while the plate and the
light bars draw. The curve differs from them in three ways; one drawing per difference:
  1 One     one input, short shader (as the light bars): the control, should survive.
  2 Two     two inputs from the core, short shader (the curve reads two).
  3 Shared  one input that the plate also reads, short shader (the curve shares the plate's).
  4 Long    the λ Ebb curve shader itself (8 KB), one unshared input.
Save, close fully, reopen: which boxes still draw, and do their bars move?"""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

LAST: dict = {}
BAR = (HERE / "bar.sksl").read_text(encoding="utf-8")
BAR2 = (HERE / "bar2.sksl").read_text(encoding="utf-8")
CURVE = (HERE.parents[1] / "lambda-tides2" / "device" / "curve.sksl").read_text(encoding="utf-8")


def extend(body, main, items, pending, control, core, **_):
    window = panel.Window(body, pending, 40, 41)
    window.plate(core, 1)                               # the plate reads output 1 ("shared")
    LAST["window"] = window
    rows = [("1 One", BAR, 2, None), ("2 Two", BAR2, 3, 4), ("3 Shared", BAR, 1, None), ("4 Long", CURVE, 5, None)]
    for i, (label, code, port, second) in enumerate(rows):
        y = 2 + 10 * i
        window.text((1, y + 2, 13, 3), label)
        window.drawing(code, core, port, (15, y, 24, 8), second=second)
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    modulator_build.main(HERE, 1, extend=extend, extra_outputs=5, wiring=[modulator_build.KNOB])
