#!/usr/bin/env python3
"""Builds Probe Ebb Check: assembles check.nitro.in (the λ Ebb Nitro DSP parts and the expected
values from lambda-tides2/port/gen_expected.cc) into probe.nitro, then builds the device with
../led/build.py, variant "ebb-check".

To refresh the expected values after a DSP change: lambda-tides2/port/build_expected.cmd."""
import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


if __name__ == "__main__":
    assemble = load("lambda_assemble", HERE.parents[1] / "lambda-tides2" / "tools" / "assemble.py")
    text = assemble.assemble(HERE / "check.nitro.in")
    (HERE / "probe.nitro").write_text(
        "// GENERATED from check.nitro.in by build.py. Do not edit.\n" + text, encoding="utf-8", newline="\n")
    load("probe_led_build", HERE.parent / "led" / "build.py").run(HERE, "ebb-check")
