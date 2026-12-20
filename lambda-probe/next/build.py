#!/usr/bin/env python3
"""Builds Probe Next: LED buttons with no read-back loop. Probes Loop Audio and Loop Value
(Andy, 2026-12-20): audio from a core that reads a setting written in a loop is dead, and a
value_inport read crashed. Here the writer reads nothing. Under each LED sit one trigger per
value, all in the same rect, each shown only while the mode holds the value BEFORE its own, so
one click sends the next value. Ramp and Output are separate settables again (no loop, so no
packing needed). The main core reads both and outputs Ramp on Out1 and to a drawn LED.
Questions: does a hidden trigger ignore clicks, and does the main core's audio follow?"""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

m, v = modulator_build.m, modulator_build.v
GREEN, AMBER, MAGENTA = "#00F099", "#EBA100", "#E61980"
SYMBOLS = HERE.parents[1] / "lambda-tides2" / "symbols"
LAST: dict = {}

# Mode: parameter id, name, stored values in order, LED colours, legend, left x, writer output.
MODES = [
    ("RAMP", "Ramp", (0, 0.5, 1), {0: GREEN, 0.5: AMBER, 1: MAGENTA},
     ("ramp-ad", "ramp-looping", "ramp-ar"), 1, 0),
    ("OUTPUT", "Output", (0, 0.25, 0.5, 0.75), {0.25: GREEN, 0.5: AMBER, 0.75: MAGENTA},
     ("output-amplitude", "output-slope-phase", "output-frequency"), 17, 1),
]


def extend(body, main, items, pending, control, core, profile=None, port=None, **_):
    children = body["fields"]["child_components#173"]["value"]
    writer = panel.extra_core(core, HERE / "writer.nitro", profile, port)
    # One trigger per value, wired to the writer's handlers in declared order (ramp_to_0 ...).
    params, triggers = [], []
    for identifier, name, values, _, _, _, out in MODES:
        param = panel.settable(control, identifier, name, 0.0, 1.0)
        panel.writes(param, writer, out, pending)
        params.append(param)
        triggers.append([panel.trigger_atom(f"{identifier}_TO_{i}", f"{name} to {i}", name)
                         for i in range(len(values))])
    every = [t for group in triggers for t in group]
    writer["fields"]["settings#6194"]["value"] = m.settings(0, 0, [m.connection(t, pending) for t in every])
    children += [*({"Object": t} for t in every), {"Object": writer}, *({"Object": p} for p in params)]
    # The main core reads both settings; it and the mapping sources move after them.
    core["fields"]["settings#6194"]["value"] = m.settings(0, 0, [m.connection(p, pending) for p in params])
    moved = [e for e in children if e.get("Object") is core or
             ("Object" in e and e["Object"]["class_id"] == 1929)]
    children[:] = [e for e in children if not any(e is x for x in moved)] + moved

    window = panel.Window(body, pending, 32, 24)
    window.plate(core, 1, extra=[(writer, 2)])
    LAST["window"] = window
    for (identifier, _, values, colours, legend, x, _), group, param in zip(MODES, triggers, params):
        for i, symbol in enumerate(legend):
            window.symbol(SYMBOLS / f"{symbol}.svg", (x + 5 * i, 3, 4, 4))
        rect = (x + 4, 8, 6, 6)
        # The trigger for value i shows only while the mode is on the value before it.
        for i, trigger in enumerate(group):
            before = values[i - 1]
            item = window.trigger(trigger, rect)
            window.shown_when(item, f"{identifier} == {before}", before == values[0])
        window.led(param, rect, colours)
    window.drawing((HERE / "led_ramp.sksl").read_text(encoding="utf-8"), core, 1, (5, 15, 6, 6))
    window.text((12, 16, 18, 3), "drawn by main core", panel.DIM, 7)
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    knob = modulator_build.KNOB
    modulator_build.main(HERE, 1, extend=extend, extra_outputs=1, wiring=[knob, knob])
