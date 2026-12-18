#!/usr/bin/env python3
"""Builds Probe Cycle Count: as Probe Cycle Read (../cycle-read/build.py), but the writer keeps
its own count instead of reading Mode."""
import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("probe_cycle_read_build", HERE.parent / "cycle-read" / "build.py")
cycle = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cycle)

if __name__ == "__main__":
    cycle.modulator_build.main(HERE, 4, extend=cycle.make_extend(HERE, reads=False), extra_outputs=1)
