#!/usr/bin/env python3
"""Builds Probe LED Pack 3: the Ramp and Output LED buttons of Probe LED Two, but both settings
live in ONE settable parameter (PACK) read and written by ONE writer core, so the device has a
single read-back loop, the one Bitwig honours (Probes LED Two and Two Swap: only the first loop
works; Two Count: an own count forgets on reload). PACK = (ramp + 3 x output) / 16.
Pack 1 and 2 (Andy, 2026-12-20): the clicks write PACK (a knob on it moved), but LEDs drawn by
shaders never changed colour, whether fed by the writer or the main core. So the LEDs are SVG
rings again (as Probes LED Toggle and Four, which worked), one lit ring per PACK value, each shown
by a plain "PACK == value" test."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

m, v = modulator_build.m, modulator_build.v
SYMBOLS = HERE.parents[1] / "lambda-tides2" / "symbols"
LAST: dict = {}

GREEN, AMBER, MAGENTA = "#00F099", "#EBA100", "#E61980"   # the symbols' own colours
RAMP_COLOURS = (GREEN, AMBER, MAGENTA)                    # by ramp 0, 1, 2
OUTPUT_COLOURS = (None, GREEN, AMBER, MAGENTA)            # by output 0 (off), 1, 2, 3


def stored(index: int):
    """PACK's stored value for an index, as the show-when test writes it (0 as proven, else exact
    sixteenths such as 0.0625)."""
    return 0 if index == 0 else index / 16


def led_colours(part):
    """{PACK value: colour} for one LED; `part(index)` is that LED's colour at an index, or None."""
    return {stored(i): part(i) for i in range(12) if part(i)}


# Button: trigger id, name, legend symbols, LED colours by PACK value, left x.
BUTTONS = [
    ("RAMP_CYCLE", "Ramp", ("ramp-ad", "ramp-looping", "ramp-ar"),
     led_colours(lambda i: RAMP_COLOURS[i % 3]), 1),
    ("OUTPUT_CYCLE", "Output", ("output-amplitude", "output-slope-phase", "output-frequency"),
     led_colours(lambda i: OUTPUT_COLOURS[i // 3]), 17),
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
    # them: the click target under the SVG rings.
    window = panel.Window(body, pending, 32, 16)
    window.plate(core, 1, extra=[(writer, 1)])
    LAST["window"] = window   # for an offline preview
    for trigger, (_, _, legend, colours, x) in zip(triggers, BUTTONS):
        for i, symbol in enumerate(legend):
            window.symbol(SYMBOLS / f"{symbol}.svg", (x + 5 * i, 3, 4, 4))
        window.trigger(trigger, (x + 4, 8, 6, 6))
        window.led(pack, (x + 4, 8, 6, 6), colours)
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    modulator_build.main(HERE, 1, extend=extend, extra_outputs=1)
