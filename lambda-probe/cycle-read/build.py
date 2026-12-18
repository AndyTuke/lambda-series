#!/usr/bin/env python3
"""Builds Probe Cycle Read (see ../led/build.py, variant "cycle-read")."""
import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("probe_led_build", HERE.parent / "led" / "build.py")
led = importlib.util.module_from_spec(spec)
spec.loader.exec_module(led)

if __name__ == "__main__":
    led.run(HERE, "cycle-read")
