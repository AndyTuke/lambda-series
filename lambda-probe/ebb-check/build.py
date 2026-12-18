#!/usr/bin/env python3
"""Builds Probe Ebb Check: the λ Ebb Nitro DSP run through a fixed script and compared with the
C++ port, inside Bitwig. Assembles check.nitro.in (the λ Ebb Nitro parts and the expected values
from lambda-tides2/port/gen_expected.cc) into probe.nitro, then builds the device. The ↗ window
shows the result as one drawing (result.sksl).

To refresh the expected values after a DSP change: lambda-tides2/port/build_expected.cmd."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import assemble  # noqa: E402
import modulator_build  # noqa: E402
import panel  # noqa: E402


def extend(body, main, items, pending, control, core, **_):
    window = panel.Window(body, pending, 48, 45)
    window.plate(core, 4)
    window.drawing((HERE / "result.sksl").read_text(encoding="utf-8"), core, 4, (4, 5, 40, 32))
    window.text((2, 1, 44, 4), "EBB SELF-CHECK", size_px=9)
    window.text((2, 38, 44, 3), "green = Nitro matches C++", panel.DIM, 6)
    window.text((2, 41, 44, 3), "bottom bar: difference (tick = limit)", panel.DIM, 6)
    panel.pop_out_slot(body, items, pending, window.panel(main))


if __name__ == "__main__":
    (HERE / "probe.nitro").write_text("// GENERATED from check.nitro.in by build.py. Do not edit.\n"
                                      + assemble.assemble(HERE / "check.nitro.in"),
                                      encoding="utf-8", newline="\n")
    modulator_build.main(HERE, 4, extend=extend, extra_outputs=1)
