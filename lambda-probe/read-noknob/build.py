#!/usr/bin/env python3
"""Builds Probe Read No Knob. Probe Read (Andy, 2026-12-21): the main core reads the Offset knob,
a hand-set settable and a click-written settable, all live. Probe Next's core, which did not
follow, had no knob input. This is Probe Read with the knob input removed, nothing else changed:
  Out1 = Hand, Out2 = Click. If both are flat, a core with no ordinary parameter input is dead."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

m, v = modulator_build.m, modulator_build.v
GREEN, MAGENTA = "#00F099", "#E61980"
LAST: dict = {}


def extend(body, main, items, pending, control, core, profile=None, port=None, **_):
    children = body["fields"]["child_components#173"]["value"]
    writer = panel.extra_core(core, HERE / "writer.nitro", profile, port)
    hand = panel.settable(control, "HAND", "Hand", 0.0, 1.0)
    click = panel.settable(control, "CLICK", "Click", 0.0, 1.0)
    panel.writes(click, writer, 0, pending)
    triggers = [panel.trigger_atom(f"CLICK_TO_{i}", f"Click to {i}", "Click") for i in range(2)]
    writer["fields"]["settings#6194"]["value"] = m.settings(0, 0, [m.connection(t, pending) for t in triggers])
    children += [*({"Object": t} for t in triggers), {"Object": writer}, {"Object": hand}, {"Object": click}]
    # The main core reads Hand and Click only (no knob, as Probe Next).
    core["fields"]["settings#6194"]["value"] = m.settings(
        0, 0, [m.connection(p, pending) for p in (hand, click)])
    moved = [e for e in children if e.get("Object") is core or
             ("Object" in e and e["Object"]["class_id"] == 1929)]
    children[:] = [e for e in children if not any(e is x for x in moved)] + moved

    window = panel.Window(body, pending, 32, 26)
    window.plate(core, 2, extra=[(writer, 1)])
    LAST["window"] = window
    for x, name in ((11, "1 Hand"), (21, "2 Click")):
        window.text((x, 1, 10, 3), name)
    window.knob(hand, (11, 5, 9, 8))
    window.knob(click, (21, 5, 9, 8))
    rect = (23, 15, 6, 6)
    for i, trigger in enumerate(triggers):
        item = window.trigger(trigger, rect)
        window.shown_when(item, f"CLICK == {1 - i}", i == 1)
    window.led(click, rect, {0: GREEN, 1: MAGENTA})
    window.text((1, 16, 21, 3), "click the LED", panel.DIM, 7)
    window.text((1, 22, 30, 3), "arrows 1 2 follow knobs 1 2?", panel.DIM, 7)
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    knob = modulator_build.KNOB
    modulator_build.main(HERE, 2, extend=extend, extra_outputs=1, wiring=[knob, knob])
