#!/usr/bin/env python3
"""Builds Probe Read Two. Probe Read (Andy, 2026-12-21): the main core reads a click-written
settable live. Probe Next's writer, whose settings the core never saw, wrote two settings
through two event outputs. This is Probe Read with a second click-written setting from the
same writer, nothing else changed: Out1 = knob, Out2 = Click A, Out3 = Click B."""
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
    params, triggers = [], []
    for out, (identifier, name) in enumerate((("CLICK_A", "Click A"), ("CLICK_B", "Click B"))):
        param = panel.settable(control, identifier, name, 0.0, 1.0)
        panel.writes(param, writer, out, pending)
        params.append(param)
        triggers.append([panel.trigger_atom(f"{identifier}_TO_{i}", f"{name} to {i}", name) for i in range(2)])
    every = [t for group in triggers for t in group]
    writer["fields"]["settings#6194"]["value"] = m.settings(0, 0, [m.connection(t, pending) for t in every])
    children += [*({"Object": t} for t in every), {"Object": writer}, *({"Object": p} for p in params)]
    core["fields"]["settings#6194"]["value"] = m.settings(
        0, 0, [m.connection(p, pending) for p in (control, *params)])
    moved = [e for e in children if e.get("Object") is core or
             ("Object" in e and e["Object"]["class_id"] == 1929)]
    children[:] = [e for e in children if not any(e is x for x in moved)] + moved

    window = panel.Window(body, pending, 32, 26)
    window.plate(core, 3, extra=[(writer, 2)])
    LAST["window"] = window
    for x, name in ((1, "1 Knob"), (11, "2 A"), (21, "3 B")):
        window.text((x, 1, 10, 3), name)
    window.knob(control, (1, 5, 9, 8))
    for (identifier, _), group, param, x in zip((("CLICK_A", 0), ("CLICK_B", 0)), triggers, params, (11, 21)):
        window.knob(param, (x, 5, 9, 8))
        rect = (x + 2, 15, 6, 6)
        for i, trigger in enumerate(group):
            item = window.trigger(trigger, rect)
            window.shown_when(item, f"{identifier} == {1 - i}", i == 1)
        window.led(param, rect, {0: GREEN, 1: MAGENTA})
    window.text((1, 16, 9, 3), "click", panel.DIM, 7)
    window.text((1, 22, 30, 3), "arrows 1 2 3 follow knobs 1 2 3?", panel.DIM, 7)
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    knob = modulator_build.KNOB
    modulator_build.main(HERE, 3, extend=extend, extra_outputs=1, wiring=[knob, knob, knob])
