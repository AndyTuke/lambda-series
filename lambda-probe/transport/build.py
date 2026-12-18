#!/usr/bin/env python3
"""Builds the Probe Transport modulator."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "lambda-common"))
import modulator_build  # noqa: E402

LABELS = ['Play', 'Bar', 'Tempo']
WIRING = [("transport", 0), ("transport", 1), ("transport", 2)]

if __name__ == "__main__":
    modulator_build.main(Path(__file__).resolve().parent, 3,
                         labels=LABELS, wiring=WIRING, native=True)
