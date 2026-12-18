#!/usr/bin/env python3
"""Builds Probe Cycle Read (and, through make_extend, Probe Cycle Count): an LED clicked to cycle
a three-way Mode, as in Polarity's Step Sequencer. A trigger under the LED fires a second core
(writer.nitro in the workspace) that sends the next mode to a settable decimal. Read: the writer
reads Mode (a loop in the graph). Count: it keeps its own count. LED 1 is a drawing, LED 2 SVG
pictures."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

m, v = modulator_build.m, modulator_build.v
NS, COLOURS = panel.NS, panel.SETTING_COLOURS


def make_extend(workspace: Path, reads: bool):
    def extend(body, main, items, pending, control, core, profile=None, port=None, **_):
        children = body["fields"]["child_components#173"]["value"]
        mode = panel.settable(control, "MODE", "Mode", 0.0, 2.0)
        trigger = panel.trigger_atom("CYCLE", "Cycle mode", "Cycle")
        writer = panel.extra_core(core, workspace / "writer.nitro", profile, port)
        panel.writes(mode, writer, 0, pending)
        wires = [m.connection(trigger, pending)]
        if reads:
            # Mode feeds the writer and the writer writes Mode: the writer's wire owns Mode
            # inline, and the child list refers back to it, so no reference points forward.
            own = m.connection(mode, [], 0)
            own["Object"]["fields"]["source_component#248"] = v("Object", mode)
            wires.insert(0, own)
        writer["fields"]["settings#6194"]["value"] = m.settings(0, 0, wires)
        children += [{"Object": trigger}, {"Object": writer}]
        children.append(panel.list_ref(pending, mode) if reads else {"Object": mode})

        window = panel.Window(body, pending, 48, 60)
        window.plate(core, 4)
        window.text((2, 1, 44, 4), "CLICK EACH LED", size_px=9)
        # LED 1: the click target under a drawn LED.
        window.trigger(trigger, (4, 7, 10, 10))
        window.drawing(panel.shader("mode_led.sksl"), writer, 1, (4, 7, 10, 10))
        window.text((1, 18, 16, 3), "drawn LED", panel.DIM, 6)
        # LED 2: the click target under SVG LED pictures (one lit ring per mode).
        window.trigger(trigger, (19, 7, 10, 10))
        vb = 'viewBox="0 0 40 40"'
        window.image(f'<svg {NS} {vb}><circle cx="20" cy="20" r="14" fill="#26272b" stroke="#55575C" '
                     f'stroke-width="3"/></svg>', (19, 7, 10, 10))
        for i, colour in enumerate(COLOURS):
            lit = window.image(f'<svg {NS} {vb}><circle cx="20" cy="20" r="14" fill="#26272b" stroke="{colour}" '
                               f'stroke-width="3"/></svg>', (19, 7, 10, 10))
            window.shown_when(lit, f"MODE == {i}", i == 0)
        window.text((16, 18, 16, 3), "SVG LED", panel.DIM, 6)
        # A trigger with nothing over it, to see what it looks like.
        window.trigger(trigger, (34, 10, 10, 4))
        window.text((31, 18, 16, 3), "plain trigger", panel.DIM, 6)
        # The Mode value, as a knob you can also turn (does the next click follow it?).
        window.text((2, 24, 44, 3), "Mode (0 green, 1 amber, 2 red)", size_px=7)
        window.knob(mode, (20, 28, 8, 6))
        panel.pop_out_slot(body, items, pending, window.panel(main))
    return extend


if __name__ == "__main__":
    modulator_build.main(HERE, 4, extend=make_extend(HERE, reads=True), extra_outputs=1)
