#!/usr/bin/env python3
"""Builds the Probe Out 8 modulator (8 outputs from one core)."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "lambda-common"))
import modulator_build  # noqa: E402

LABELS = ['Out1', 'Out2', 'Out3', 'Out4', 'Out5', 'Out6', 'Out7', 'Out8']
WIRING = [("transport", 1)]

if __name__ == "__main__":
    modulator_build.main(Path(__file__).resolve().parent, 8,
                         labels=LABELS, wiring=WIRING, native=True, compact=True)
