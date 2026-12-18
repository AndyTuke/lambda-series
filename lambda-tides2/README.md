# lambda-tides2: λ Ebb

The Bitwig modulator port of Tides 2 (Mutable Instruments, MIT, Emilie Gillet). Device name λ Ebb; no upstream names in the device. Built from Roger's brief ([docs/research/tides2.md](../docs/research/tides2.md)) and Victor's layout ([docs/ui/lambda-ebb.md](../docs/ui/lambda-ebb.md)).

- `reference/`: the native harness that renders the upstream code for comparison (its README has the build and the cases).
- `tools/gen_tables.py`: writes `nitro/tables.nitrofrag`, the five constant tables (14,870 values: the 12,300-entry waveshaper table as `i16`, two fold tables and two pitch tables). `--check` proves every value equals the upstream one. The pitch tables are padded to their declared 257 entries with a zero, as C++ does. The factory test's sine table is left out.
- `tools/check_tables_compile.py`: compiles a stub core holding every table with the exact Bitwig 6.1.10 compiler (about 49 KB compiled, under a second).
- `nitro/`: the Nitro source. Nitro has no include, so the device source is assembled from parts at build time.

Nitro literals: plain decimals only (no exponent), so the generator prints nine significant digits.
