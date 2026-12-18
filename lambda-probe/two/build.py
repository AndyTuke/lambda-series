#!/usr/bin/env python3
"""Builds the probe modulator with 2 output(s)."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "lambda-common"))
import modulator_build  # noqa: E402

if __name__ == "__main__":
    modulator_build.main(Path(__file__).resolve().parent, 2)
