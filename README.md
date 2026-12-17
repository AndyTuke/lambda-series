# λ-series

VST3 and CLAP plugins built with JUCE on open-source Eurorack module DSP, by the Transwarp Development Project.

Every control that has a CV input on the hardware is a host modulation target. Modulation outputs are sent as MIDI CC.

## Credit

The DSP in this project is by **Emilie Gillet** and was released as open source by **Mutable Instruments**. Each plugin is based on her original module code (MIT licence). This project is independent and is not affiliated with or endorsed by Mutable Instruments. Details are in [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).

## Layout

| Path | What it is |
|---|---|
| `third_party/eurorack` | Upstream source, pinned git submodule. Never edited. |
| `cmake/upstream` | Builds the shared `stmlib` code once. |
| `core` | The `lambda::Module` interface and `RateBlockAdapter` (host rate and block size to native). No JUCE. |
| `adapters/<module>` | One adapter per module, wrapping the upstream DSP. |

Not built yet: the JUCE plugin shell.

## Build and test

```
git submodule update --init --depth 1 third_party/eurorack
git -C third_party/eurorack submodule update --init --depth 1 stmlib
cmake -S . -B build -T ClangCL     # Windows; elsewhere use -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Status

| Module | Adapter | Test |
|---|---|---|
| Plaits (working title: Macro Oscillator) | Renders at native 48 kHz, MIDI note and gate in | Pitch and audibility smoke test |
| (core) rate/block adapter | Any host rate and block size, sample-accurate notes, reports latency | Pitch, level, timing, block-size independence, filter response |

## Licence

Our own code: licence to be decided. Upstream code keeps its own MIT notices.
