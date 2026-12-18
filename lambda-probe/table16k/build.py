#!/usr/bin/env python3
"""Builds the Probe Table 16k modulator (16000 constant table values in one core)."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "lambda-common"))
import modulator_build  # noqa: E402

LABELS = ["Ramp", "Hash", "Done"]

if __name__ == "__main__":
    modulator_build.main(Path(__file__).resolve().parent, 3, labels=LABELS, row_height=3)
