#!/usr/bin/env python3
"""Builds Probe Buttons (see ../selector/build.py)."""
import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("probe_selector_build", HERE.parent / "selector" / "build.py")
selector = importlib.util.module_from_spec(spec)
spec.loader.exec_module(selector)

if __name__ == "__main__":
    selector.modulator_build.main(HERE, 1, extend=selector.make_extend("buttons"))
