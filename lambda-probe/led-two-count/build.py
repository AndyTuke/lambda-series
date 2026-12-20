#!/usr/bin/env python3
"""Builds Probe LED Two Count: LED Two with writers that keep their own count (no loop). Built by ../led-two/build.py."""
import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("probe_led_two_build", HERE.parent / "led-two" / "build.py")
two = importlib.util.module_from_spec(spec)
spec.loader.exec_module(two)

if __name__ == "__main__":
    two.modulator_build.main(HERE, 1, extend=two.make_extend(HERE, reads=False), extra_outputs=1)
