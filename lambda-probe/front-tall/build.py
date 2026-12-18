#!/usr/bin/env python3
"""Builds Probe Front Tall (see ../front/build.py): the same front panel in a 48 x 90 window."""
import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("probe_front_build", HERE.parent / "front" / "build.py")
front = importlib.util.module_from_spec(spec)
spec.loader.exec_module(front)

if __name__ == "__main__":
    front.modulator_build.main(HERE, 4, extend=front.make_extend("tall"), extra_outputs=1)
