#!/usr/bin/env python3
"""Builds Probe Read Steps. Probes Read, Read No Knob and Read Two (Andy, 2026-12-21): the main
core reads click-written settables live, with or without a knob input, one or two of them.
Probe Next, which did not follow, also stepped through three and four values (0, 0.5, 1 and
0, 0.25, 0.5, 0.75), a trigger per value. This is Read Two with Next's values, the pattern
λ Ebb's mode buttons need: Out1 = knob, Out2 = Ramp, Out3 = Output."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

m, v = modulator_build.m, modulator_build.v
GREEN, AMBER, MAGENTA = "#00F099", "#EBA100", "#E61980"
LAST: dict = {}

# Mode: parameter id, name, stored values in order, LED colours, left x.
MODES = [
    ("RAMP", "Ramp", (0, 0.5, 1), {0: GREEN, 0.5: AMBER, 1: MAGENTA}, 11),
    ("OUTPUT", "Output", (0, 0.25, 0.5, 0.75), {0.25: GREEN, 0.5: AMBER, 0.75: MAGENTA}, 21),
]


def extend(body, main, items, pending, control, core, profile=None, port=None, **_):
    children = body["fields"]["child_components#173"]["value"]
    writer = panel.extra_core(core, HERE / "writer.nitro", profile, port)
    params, triggers = [], []
    for out, (identifier, name, values, _, _) in enumerate(MODES):
        param = panel.settable(control, identifier, name, 0.0, 1.0)
        panel.writes(param, writer, out, pending)
        params.append(param)
        triggers.append([panel.trigger_atom(f"{identifier}_TO_{i}", f"{name} to {i}", name)
                         for i in range(len(values))])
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
    for x, name in ((1, "1 Knob"), (11, "2 Ramp"), (21, "3 Output")):
        window.text((x, 1, 10, 3), name)
    window.knob(control, (1, 5, 9, 8))
    for (identifier, _, values, colours, x), group, param in zip(MODES, triggers, params):
        window.knob(param, (x, 5, 9, 8))
        rect = (x + 2, 15, 6, 6)
        # The trigger for value i shows only while the mode is on the value before it.
        for i, trigger in enumerate(group):
            before = values[i - 1]
            item = window.trigger(trigger, rect)
            window.shown_when(item, f"{identifier} == {before}", before == values[0])
        window.led(param, rect, colours)
    window.text((1, 16, 9, 3), "click", panel.DIM, 7)
    window.text((1, 22, 30, 3), "arrows 1 2 3 follow knobs 1 2 3?", panel.DIM, 7)
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    knob = modulator_build.KNOB
    modulator_build.main(HERE, 3, extend=extend, extra_outputs=1, wiring=[knob, knob, knob])
