"""AST builders for the modulator preflight, derived from the exact compiler.

The gate wants a Python entry per Nitro source (`nitro_ast.SOURCES`) so it can check
the readable source against the built AST. Our builders compile the readable source
with the exact-version compiler, so the AST here comes from the same compiler output.
"""
from __future__ import annotations

import json
import os
from pathlib import Path
import sys
import tempfile

BLUEPRINT = Path(os.environ.get("LAMBDA_BLUEPRINT", r"D:\Dev\bitwig-devices-blueprint"))
sys.path[:0] = [str(BLUEPRINT), str(BLUEPRINT / "scripts")]

import compiler_profiles  # noqa: E402
from bitwig_nitro import decompile_nitrobin  # noqa: E402


def make_sources(workspace_file: str) -> dict:
    """SOURCES mapping for the workspace that owns `workspace_file`."""
    workspace = Path(workspace_file).resolve().parent
    project = json.loads((workspace / "bitwig-project.json").read_text(encoding="utf-8"))
    target = project["target"]
    inputs = BLUEPRINT / "local/host-tools" / f"{target['platform']}-bitwig-{target['bitwigVersion']}" / "compiler-inputs.json"

    def builder(relative: str):
        def build():
            _, profile = compiler_profiles.validate_inputs(inputs)
            with tempfile.TemporaryDirectory(prefix="lambda-ast-") as scratch:
                out = Path(scratch) / "core.nitrobin"
                compiler_profiles.compile_source(workspace / relative, out, inputs)
                return decompile_nitrobin(compiler_profiles.unpack_ast(out.read_bytes(), profile))
        return build

    return {relative: builder(relative) for relative in project["sources"]["nitro"]}
