#!/usr/bin/env python3
"""Builds Probe LED Pack: the Ramp and Output LED buttons of Probe LED Two, but both settings
live in ONE settable parameter (PACK) read and written by ONE writer core. So the device has a
single read-back loop, the one Bitwig honours (Probes LED Two and Two Swap: only the first loop
works; Two Count: an own count forgets on reload). The writer unpacks PACK every frame and its
display output (ramp, output) drives two drawn LEDs, since one show-when test per LED colour
cannot see inside a packed value."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

m, v = modulator_build.m, modulator_build.v
SYMBOLS = HERE.parents[1] / "lambda-tides2" / "symbols"
LAST: dict = {}

# Button: trigger id, name, legend symbols, LED shader, left x.
BUTTONS = [
    ("RAMP_CYCLE", "Ramp", ("ramp-ad", "ramp-looping", "ramp-ar"), "led_ramp.sksl", 1),
    ("OUTPUT_CYCLE", "Output", ("output-amplitude", "output-slope-phase", "output-frequency"),
     "led_output.sksl", 17),
]


def extend(body, main, items, pending, control, core, profile=None, port=None, **_):
    children = body["fields"]["child_components#173"]["value"]
    pack = panel.settable(control, "PACK", "Modes", 0.0, 1.0)
    triggers = [panel.trigger_atom(identifier, f"Cycle {name}", name) for identifier, name, *_ in BUTTONS]
    writer = panel.extra_core(core, HERE / "writer.nitro", profile, port)
    panel.writes(pack, writer, 0, pending)
    # The writer's inputs, in declared order: the pack (its wire owns PACK inline, and the child
    # list refers back to it after the writer: Probe Cycle Read's wiring), then each trigger.
    own = m.connection(pack, [], 0)
    own["Object"]["fields"]["source_component#248"] = v("Object", pack)
    writer["fields"]["settings#6194"]["value"] = m.settings(
        0, 0, [own, *(m.connection(trigger, pending) for trigger in triggers)])
    children += [*({"Object": trigger} for trigger in triggers), {"Object": writer}, panel.list_ref(pending, pack)]

    # The window: the plate, then per button its three symbols in a row and the 6 x 6 LED below
    # them: the click target under a drawing fed by the writer's display (ramp, output).
    window = panel.Window(body, pending, 32, 16)
    window.plate(core, 1)
    LAST["window"] = window   # for an offline preview
    for trigger, (_, _, legend, shader, x) in zip(triggers, BUTTONS):
        for i, symbol in enumerate(legend):
            window.symbol(SYMBOLS / f"{symbol}.svg", (x + 5 * i, 3, 4, 4))
        window.trigger(trigger, (x + 4, 8, 6, 6))
        window.drawing((HERE / shader).read_text(encoding="utf-8"), writer, 1, (x + 4, 8, 6, 6))
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    modulator_build.main(HERE, 1, extend=extend, extra_outputs=1)
