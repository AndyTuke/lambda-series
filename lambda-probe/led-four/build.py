#!/usr/bin/env python3
"""Builds Probe LED Four: one LED button and nothing else, wired exactly as λ Ebb rev 9's Output
LED. A trigger under the ring fires the writer core, which sends the next of four values to a
settable decimal stored from 0 to 1 (0, 0.25, 0.5, 0.75). The ring is dark for the first and lit
green, amber or red for the others (Probe LED Toggle proved three steps; this checks four and off)."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

m, v = modulator_build.m, modulator_build.v
GREEN, AMBER, RED = "#00F099", "#EBA100", "#FF3322"   # λ Ebb's green and amber, and a red


def extend(body, main, items, pending, control, core, profile=None, port=None, **_):
    children = body["fields"]["child_components#173"]["value"]
    mode = panel.settable(control, "MODE", "Mode", 0.0, 1.0)
    trigger = panel.trigger_atom("MODE_CYCLE", "Cycle Mode", "Mode")
    writer = panel.extra_core(core, HERE / "writer.nitro", profile, port)
    panel.writes(mode, writer, 0, pending)
    # The writer reads Mode and writes it: its wire owns Mode inline, and the child list refers
    # back to it after the writer, so no reference points forward (Probe Cycle Read's wiring).
    own = m.connection(mode, [], 0)
    own["Object"]["fields"]["source_component#248"] = v("Object", mode)
    writer["fields"]["settings#6194"]["value"] = m.settings(0, 0, [own, m.connection(trigger, pending)])
    children += [{"Object": trigger}, {"Object": writer}, panel.list_ref(pending, mode)]

    # The window: the plate, and one 6 x 6 LED button in the middle (Ebb's size).
    window = panel.Window(body, pending, 16, 16)
    window.plate(core, 1, extra=[(writer, 1)])
    window.trigger(trigger, (5, 5, 6, 6))
    window.led(mode, (5, 5, 6, 6), {0.25: GREEN, 0.5: AMBER, 0.75: RED})   # 0: off
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    modulator_build.main(HERE, 1, extend=extend, extra_outputs=1)
