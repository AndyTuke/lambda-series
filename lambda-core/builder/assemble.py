#!/usr/bin/env python3
"""Assembles a Nitro source from parts, and optionally compiles it with the exact compiler.

Nitro has no include, so a template names its parts on lines of the form
`    //@include ramp_generator.nitrofrag` (paths relative to the template's folder).

    python lambda-core/builder/assemble.py <template> <output.nitro>       assemble only
    python lambda-core/builder/assemble.py <template> --compile             assemble into a scratch folder and
                                                              compile with the Bitwig 6.1.10 compiler
"""
import os
import re
import sys
import tempfile
import time
from pathlib import Path

BLUEPRINT = Path(os.environ.get("LAMBDA_BLUEPRINT", r"D:\Dev\bitwig-devices-blueprint"))
INPUTS = BLUEPRINT / "local/host-tools/windows-x86_64-bitwig-6.1.10/compiler-inputs.json"
INCLUDE = re.compile(r"^[ \t]*//@include[ \t]+(\S+)[ \t]*$", re.M)


def assemble(template: Path) -> str:
    def part(match):
        return (template.parent / match.group(1)).read_text(encoding="utf-8").rstrip("\n")
    return INCLUDE.sub(part, template.read_text(encoding="utf-8"))


def compile_text(text: str) -> tuple[int, float]:
    sys.path[:0] = [str(BLUEPRINT), str(BLUEPRINT / "scripts")]
    import compiler_profiles
    with tempfile.TemporaryDirectory(prefix="ebb-", dir=r"D:\Dev\tmp") as scratch:
        source = Path(scratch) / "assembled.nitro"
        source.write_text(text, encoding="utf-8")
        started = time.time()
        compiler_profiles.compile_source(source, Path(scratch) / "out.bin", INPUTS)
        return (Path(scratch) / "out.bin").stat().st_size, time.time() - started


if __name__ == "__main__":
    template = Path(sys.argv[1]).resolve()
    text = assemble(template)
    if sys.argv[2] == "--compile":
        size, seconds = compile_text(text)
        print(f"{template.name}: compiled to {size} bytes in {seconds:.1f} s")
    else:
        Path(sys.argv[2]).write_text(text, encoding="utf-8", newline="\n")
        print(f"wrote {sys.argv[2]}")
