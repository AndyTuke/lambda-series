# lambda-tides2: λ Ebb

The Bitwig modulator port of Tides 2 (Mutable Instruments, MIT, Emilie Gillet). Device name λ Ebb; no upstream names in the device. Built from Roger's brief ([docs/research/tides2.md](../docs/research/tides2.md)) and Victor's layout ([docs/ui/lambda-ebb.md](../docs/ui/lambda-ebb.md)).

- `reference/`: the native harness that renders the upstream code for comparison (its README has the build and the cases).
- `tools/gen_tables.py`: writes `nitro/tables.nitrofrag`, the five constant tables (14,870 values: the 12,300-entry waveshaper table as `i16`, two fold tables and two pitch tables). `--check` proves every value equals the upstream one. The pitch tables are padded to their declared 257 entries with a zero, as C++ does. The factory test's sine table is left out.
- `tools/check_tables_compile.py`: compiles a stub core holding every table with the exact Bitwig 6.1.10 compiler (about 49 KB compiled, under a second).
- `port/`: each module of the port written in the subset of C++ that maps one to one onto Nitro (global state, fixed arrays, plain functions, f32 and i32, no pointers or templates). `check_port.cc` runs the upstream code and the port side by side on identical inputs and compares every sample; `build_check.cmd` builds and runs it with precise maths and with fast-math. A deliberate one-constant change is caught, so a zero means a match.
- `nitro/`: the Nitro source, one `.nitrofrag` per module, each a line-for-line copy of its `port/` file. Nitro has no include, so `lambda-core/builder/assemble.py` builds a `.nitro` from a template's `//@include` lines, and `--compile` compiles it with the exact 6.1.10 compiler.

**Status**
- Tables: done (14,870 values, exact).
- Ramp generator: ported; matches upstream exactly in all 48 cases (3 ramp modes x 4 output modes x free or clocked x Low and Medium), with precise maths and with MSVC fast-math; the Nitro copy compiles. Bitwig's own fast-math may round differently; that shows only in Bitwig.
- Ramp shaper and waveshaper: ported; match upstream exactly (all 3 ramp modes, all 12 wavetable rows, moving phase shift and pulse width), precise and fast-math; the Nitro copy compiles with the tables and the ramp generator. The upstream quirk where an input of exactly 1.0 reads table entry 0 is essential: removing it leaves AD and AR slopes stuck at full level (the check shows a difference of 1).
- Slope generator (PolySlopeGenerator): ported; matches upstream run one sample at a time exactly with precise maths in all 72 cases (3 ramp modes × 4 output modes × free or clocked × Low, Medium and a high span where the anti-aliasing cuts in), with every knob sweeping its full range. Fast-math differs by at most 0.0002 V. A deliberate error in the anti-aliasing curve shows up as 0.005. The Nitro copy compiles (53 KB with the tables).
- This check found a bug in the ramp shaper port: `frequency + phase_shift - previous` must be `frequency + (phase_shift - previous)`, as upstream adds them. It only matters with the pulse width at its limit, so the shaper check now drives the pulse width over its full range.
- Reference renders (`port/build_compare.cmd`): the port reproduces all 72 recorded block-1 renders exactly, every sample of all four outputs, and the gate columns agree. Against the block-8 renders (the hardware's block size) the large differences turned out to be the start-up alone: upstream glides from frequency 0.01 and every other knob from 0 across its first block, which leaves a lasting phase offset in looping and in slow AR. With that first block copied, block 8 matches within 0.0036 V in all 72 cases (rounding that builds up in the looping phase over 4 s). So rendering one sample at a time, as the Nitro device does, changes nothing but that start-up.
- Next: the first playable device.

Nitro literals: plain decimals only (no exponent), so the generator prints nine significant digits.
