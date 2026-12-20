#!/usr/bin/env python3
"""Builds Probe LED Pack: the Ramp and Output LED buttons of Probe LED Two, but both settings
live in ONE settable parameter (PACK) read and written by ONE writer core. So the device has a
single read-back loop, the one Bitwig honours (Probes LED Two and Two Swap: only the first loop
works; Two Count: an own count forgets on reload). Two drawn LEDs show the unpacked settings,
since one show-when test per LED colour cannot see inside a packed value.
Rev 2: rev 1's LEDs, fed by the writer, never changed colour (Andy, 2026-12-20). Now the main
core reads PACK (read only: no loop) and feeds the LEDs, as Ebb's curve display is fed, and a
temporary knob on PACK shows whether the clicks write at all."""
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
    # The main core reads PACK instead of the hidden Offset knob. It and the mapping sources that
    # read it move after PACK, so every reference points back.
    core["fields"]["settings#6194"]["value"] = m.settings(0, 0, [m.connection(pack, pending)])
    moved = [entry for entry in children if entry.get("Object") is core or
             ("Object" in entry and entry["Object"]["class_id"] == 1929)]
    children[:] = [entry for entry in children if not any(entry is e for e in moved)] + moved

    # The window: the plate, then per button its three symbols in a row and the 6 x 6 LED below
    # them: the click target under a drawing fed by the main core's display (ramp, output).
    window = panel.Window(body, pending, 32, 24)
    window.plate(core, 1, extra=[(writer, 1)])
    LAST["window"] = window   # for an offline preview
    for trigger, (_, _, legend, shader, x) in zip(triggers, BUTTONS):
        for i, symbol in enumerate(legend):
            window.symbol(SYMBOLS / f"{symbol}.svg", (x + 5 * i, 3, 4, 4))
        window.trigger(trigger, (x + 4, 8, 6, 6))
        window.drawing((HERE / shader).read_text(encoding="utf-8"), core, 1, (x + 4, 8, 6, 6))
    # Temporary: the stored PACK, so a failed test shows whether the click or the drawing failed.
    window.knob(pack, (12, 15, 8, 7))
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    modulator_build.main(HERE, 1, extend=extend, extra_outputs=1)
