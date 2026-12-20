#!/usr/bin/env python3
"""Builds Probe LED Two: two LED buttons side by side and nothing else, each wired exactly as in
λ Ebb rev 9, each with its own writer core. Ramp: three values stored as 0, 0.5, 1, lit green,
amber, magenta. Output: four values stored as 0, 0.25, 0.5, 0.75, dark first. Each has its
symbols above it as a fixed legend; the LED alone shows the setting. Probes LED Toggle and Four
proved one button; this checks two writer cores in one device. Probes LED Two Swap and
LED Two Count build from here with the order swapped, or with writers that keep their own count."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

m, v = modulator_build.m, modulator_build.v
GREEN, AMBER, MAGENTA = "#00F099", "#EBA100", "#E61980"   # the symbols' own colours
SYMBOLS = HERE.parents[1] / "lambda-tides2" / "symbols"
LAST: dict = {}

# Button: parameter id, name, legend symbols, LED colours by stored value. Its writer is
# writer_<key>.nitro in the workspace being built.
BUTTONS = {
    "ramp": ("RAMP_MODE", "Ramp", ("ramp-ad", "ramp-looping", "ramp-ar"), {0: GREEN, 0.5: AMBER, 1: MAGENTA}),
    "output": ("OUTPUT_MODE", "Output", ("output-amplitude", "output-slope-phase", "output-frequency"),
               {0.25: GREEN, 0.5: AMBER, 0.75: MAGENTA}),   # 0: off
}


def make_extend(workspace: Path, order=("ramp", "output"), reads: bool = True):
    """`order`: the buttons left to right, also the order they are made in. `reads`: each writer
    reads the setting it writes (a loop in the graph); else it keeps its own count."""
    def extend(body, main, items, pending, control, core, profile=None, port=None, **_):
        _extend(workspace, order, reads, body, main, items, pending, control, core, profile, port)
    return extend


def _extend(workspace, order, reads, body, main, items, pending, control, core, profile, port):
    children = body["fields"]["child_components#173"]["value"]
    # Each button: a settable mode, its trigger and its writer. A reading writer's wire owns the
    # mode inline, and the child list refers back to it after the writer, so no reference points
    # forward (Probe Cycle Read's wiring, as in Ebb).
    built = []
    for slot, key in enumerate(order):
        identifier, name, legend, colours = BUTTONS[key]
        mode = panel.settable(control, identifier, name, 0.0, 1.0)
        trigger = panel.trigger_atom(f"{identifier}_CYCLE", f"Cycle {name}", name)
        writer = panel.extra_core(core, workspace / f"writer_{key}.nitro", profile, port)
        panel.writes(mode, writer, 0, pending)
        wires = [m.connection(trigger, pending)]
        if reads:
            own = m.connection(mode, [], 0)
            own["Object"]["fields"]["source_component#248"] = v("Object", mode)
            wires.insert(0, own)
        writer["fields"]["settings#6194"]["value"] = m.settings(0, 0, wires)
        children += [{"Object": trigger}, {"Object": writer}]
        children.append(panel.list_ref(pending, mode) if reads else {"Object": mode})
        built.append((mode, trigger, writer, legend, colours, 1 + 16 * slot))

    # The window: the plate (fed by both writers, so each has a consumer), then per button its
    # three symbols in a row and the 6 x 6 LED centred below them.
    window = panel.Window(body, pending, 32, 16)
    window.plate(core, 1, extra=[(writer, 1) for _, _, writer, *_ in built])
    LAST["window"] = window   # for an offline preview
    for mode, trigger, _, legend, colours, x in built:
        for i, symbol in enumerate(legend):
            window.symbol(SYMBOLS / f"{symbol}.svg", (x + 5 * i, 3, 4, 4))
        window.trigger(trigger, (x + 4, 8, 6, 6))
        window.led(mode, (x + 4, 8, 6, 6), colours)
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    modulator_build.main(HERE, 1, extend=make_extend(HERE), extra_outputs=1)
