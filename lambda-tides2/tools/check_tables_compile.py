#!/usr/bin/env python3
"""Compiles a stub Nitro core holding every generated table, with the exact-version compiler.

Proves the tables are accepted together in one core and reports the compiled size. Run from
anywhere; needs the Device Blueprints host tools (tools/nitro/README.md) and JAVA_HOME.
"""
import os
import sys
import tempfile
import time
from pathlib import Path

BLUEPRINT = Path(os.environ.get("LAMBDA_BLUEPRINT", r"D:\Dev\bitwig-devices-blueprint"))
sys.path[:0] = [str(BLUEPRINT), str(BLUEPRINT / "scripts")]
import compiler_profiles  # noqa: E402

HERE = Path(__file__).resolve().parent
INPUTS = BLUEPRINT / "local/host-tools/windows-x86_64-bitwig-6.1.10/compiler-inputs.json"

STUB = """component tides_tables_check
{
    audio_inport f32 x = 0.0;
    audio_outport f32 out0;

%s
    process
    {
        i32 i = cast(x, i32);
        out0 = cast(lut_wavetable[i %% 12300], f32) + lut_bipolar_fold[i %% 1028]
             + lut_unipolar_fold[i %% 1028] + lut_pitch_ratio_high[i %% 257] + lut_pitch_ratio_low[i %% 257];
    }
}
"""

with tempfile.TemporaryDirectory(prefix="tides-tables-", dir=r"D:\Dev\tmp") as scratch:
    source = Path(scratch) / "check.nitro"
    source.write_text(STUB % (HERE.parent / "nitro" / "tables.nitrofrag").read_text(encoding="utf-8"), encoding="utf-8")
    started = time.time()
    compiler_profiles.compile_source(source, Path(scratch) / "check.bin", INPUTS)
    print(f"compiled {source.stat().st_size} bytes of source to {(Path(scratch) / 'check.bin').stat().st_size} bytes in {time.time() - started:.1f} s")
