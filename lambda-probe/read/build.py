#!/usr/bin/env python3
"""Builds Probe Read: what can the main core read? Probe Next (Andy, 2026-12-21): the LEDs step
and survive reload, but the main core's output never follows the settings. Every core so far
that read a settable it did not write got nothing (Ebb rev 6, Pack 1 and 2, rev 13, Loop
Audio, Next), loop or not. Three outputs separate the causes:
  Out1 = Offset knob (ordinary parameter): does the main core run at all?
  Out2 = Hand, a settable nobody writes, turned by hand on its knob: can a core read a settable?
  Out3 = Click, a settable the writer sets on a click: can a core read an event-written one?"""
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
    # The main core reads knob, Hand and Click; it and the mapping sources move after them.
    core["fields"]["settings#6194"]["value"] = m.settings(
        0, 0, [m.connection(p, pending) for p in (control, hand, click)])
    moved = [e for e in children if e.get("Object") is core or
             ("Object" in e and e["Object"]["class_id"] == 1929)]
    children[:] = [e for e in children if not any(e is x for x in moved)] + moved

    window = panel.Window(body, pending, 32, 26)
    window.plate(core, 3, extra=[(writer, 1)])
    LAST["window"] = window
    for x, name in ((1, "1 Knob"), (11, "2 Hand"), (21, "3 Click")):
        window.text((x, 1, 10, 3), name)
    window.knob(control, (1, 5, 9, 8))
    window.knob(hand, (11, 5, 9, 8))
    window.knob(click, (21, 5, 9, 8))
    rect = (23, 15, 6, 6)
    for i, trigger in enumerate(triggers):
        item = window.trigger(trigger, rect)
        window.shown_when(item, f"CLICK == {1 - i}", i == 1)
    window.led(click, rect, {0: GREEN, 1: MAGENTA})
    window.text((1, 16, 21, 3), "click the LED", panel.DIM, 7)
    window.text((1, 22, 30, 3), "arrows 1 2 3 follow knobs 1 2 3?", panel.DIM, 7)
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    knob = modulator_build.KNOB
    modulator_build.main(HERE, 3, extend=extend, extra_outputs=1, wiring=[knob, knob, knob])
