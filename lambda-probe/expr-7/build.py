#!/usr/bin/env python3
"""Builds Probe Expr 7 (see ../expr/build.py)."""
import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("probe_expr_build", HERE.parent / "expr" / "build.py")
expr = importlib.util.module_from_spec(spec)
spec.loader.exec_module(expr)

if __name__ == "__main__":
    expr.modulator_build.main(HERE, 1, extend=expr.make_extend(7), extra_outputs=1)
