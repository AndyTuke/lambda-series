#!/usr/bin/env python3
"""Checks layout.json (no overlaps, everything inside the window, text fits) and prints the
window as a character map. Exit code 1 if there is a problem. The build runs the same check."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import layout  # noqa: E402

# The longest text Bitwig draws in each of its own controls (entry names, default names).
LONGEST = {"range_stepper": "Medium", "ramp_stepper": "Looping", "output_stepper": "Slope/Phase",
           "gate_popup": "Notes", "name_1": "Out1", "name_2": "Out2", "name_3": "Out3", "name_4": "Out4"}

if __name__ == "__main__":
    data = layout.load(HERE / "layout.json")
    print(layout.picture(data))
    problems = layout.check(data, LONGEST)
    print("\n" + ("\n".join(problems) if problems else "Layout ok: no overlaps, all inside, all text fits."))
    sys.exit(1 if problems else 0)
