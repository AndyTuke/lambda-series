#!/usr/bin/env python3
"""Writes probe.nitro for the table-size probe.

Two constant tables of N entries each: a float ramp (the knob reads it back as -1 to +1, so a
truncated or zeroed table shows as a flat output) and an integer table of pseudo-random
values that the core checks itself against a hash computed here (a mismatch shows on
the second output). Usage: gen_table_probe.py N > probe.nitro
"""
import sys

MOD = 1000003


def tables(n: int):
    ramp = [i / (n - 1) for i in range(n)]
    data = [(i * 7919 + (i * i) % 251) % 256 for i in range(n)]
    acc = 0
    for value in data:
        acc = (acc * 31 + value) % MOD
    return ramp, data, acc


def source(n: int) -> str:
    ramp, data, expect = tables(n)
    ramp_text = ", ".join(f"{x:.7f}" for x in ramp)
    data_text = ", ".join(str(x) for x in data)
    return f"""// Probe: can a Nitro core hold {2 * n} constant table values?
// Out 1 reads the float ramp table at the Offset knob position and returns -1 to +1, so it follows the knob
// (-100% to +100%) one to one.
// Out 2 is 0 while the core hashes the integer table, 1 if it matches, 0.25 if it does not.
// Out 3 is how far through the hash it is.
component lambda_probe_table_{n}
{{
    audio_inport f32 offset = 0.0;

    audio_outport f32 out0;
    audio_outport f32 out1;
    audio_outport f32 out2;

    f32[{n}] ramp = [{ramp_text}];
    i32[{n}] data = [{data_text}];
    i32 position = 0;
    i32 hash = 0;
    f32 verdict = 0.0;

    process
    {{
        // Hash 128 entries per frame, so no frame does a long loop.
        for (i32 step = 0; step < 128 && position < {n}; ++step)
        {{
            hash = (hash * 31 + data[position]) % {MOD};
            position++;
            if (position == {n})
            {{
                verdict = 0.25;
                if (hash == {expect}) {{ verdict = 1.0; }}
            }}
        }}

        f32 knob = fmin(1.0, fmax(0.0, 0.5 + 0.5 * offset));
        i32 index = cast(knob * {float(n - 1)}, i32);
        out0 = 2.0 * ramp[index] - 1.0;
        out1 = verdict;
        out2 = cast(position, f32) / {float(n)};
    }}
}}
"""


if __name__ == "__main__":
    sys.stdout.write(source(int(sys.argv[1])))
