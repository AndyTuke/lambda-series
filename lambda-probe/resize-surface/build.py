#!/usr/bin/env python3
"""Builds Probe Resize Surface (see ../scope/build.py)."""
import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("probe_scope_build", HERE.parent / "scope" / "build.py")
scope = importlib.util.module_from_spec(spec)
spec.loader.exec_module(scope)

if __name__ == "__main__":
    scope.modulator_build.main(HERE, 1, extend=scope.make_extend("surface"), extra_outputs=1)
