# lambda-tides2: λ Ebb

The Bitwig modulator port of Tides 2 (Mutable Instruments, MIT, Emilie Gillet). Device name λ Ebb; no upstream names in the device. Built from Roger's brief ([docs/research/tides2.md](../docs/research/tides2.md)) and Victor's layout ([docs/ui/lambda-ebb.md](../docs/ui/lambda-ebb.md)).

- `reference/`: the native harness that renders the upstream code for comparison (its README has the build and the cases).
- `tools/gen_tables.py`: writes `nitro/tables.nitrofrag`, the five constant tables (14,870 values: the 12,300-entry waveshaper table as `i16`, two fold tables and two pitch tables). `--check` proves every value equals the upstream one. The pitch tables are padded to their declared 257 entries with a zero, as C++ does. The factory test's sine table is left out.
- `tools/check_tables_compile.py`: compiles a stub core holding every table with the exact Bitwig 6.1.10 compiler (about 49 KB compiled, under a second).
- `port/`: each module of the port written in the subset of C++ that maps one to one onto Nitro (global state, fixed arrays, plain functions, f32 and i32, no pointers or templates). `check_port.cc` runs the upstream code and the port side by side on identical inputs and compares every sample; `build_check.cmd` builds and runs it with precise maths and with fast-math. A deliberate one-constant change is caught, so a zero means a match.
- `nitro/`: the Nitro source, one `.nitrofrag` per module, each a line-for-line copy of its `port/` file. Nitro has no include, so `tools/assemble.py` builds a `.nitro` from a template's `//@include` lines, and `--compile` compiles it with the exact 6.1.10 compiler.

**Status**
- Tables: done (14,870 values, exact).
- Ramp generator: ported; matches upstream exactly in all 48 cases (3 ramp modes x 4 output modes x free or clocked x Low and Medium), with precise maths and with MSVC fast-math; the Nitro copy compiles. Bitwig's own fast-math may round differently; that shows only in Bitwig.
- Ramp shaper and waveshaper: ported; match upstream exactly (all 3 ramp modes, all 12 wavetable rows, moving phase shift and pulse width), precise and fast-math; the Nitro copy compiles with the tables and the ramp generator. The upstream quirk where an input of exactly 1.0 reads table entry 0 is essential: removing it leaves AD and AR slopes stuck at full level (the check shows a difference of 1).
- Next: the slope generator (PolySlopeGenerator), which combines these per output mode.

Nitro literals: plain decimals only (no exponent), so the generator prints nine significant digits.
