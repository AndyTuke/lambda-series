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
| `plugin` | The JUCE shell (generic `ModuleProcessor`) and one plugin target per product: VST3, CLAP and Standalone. JUCE lives only here. |

Not built yet: custom editors, and plugins for further modules. See [backlog.md](backlog.md).

## Build and test

```
git submodule update --init --depth 1 third_party/eurorack third_party/clap-juce-extensions
git -C third_party/eurorack submodule update --init --depth 1 stmlib
git -C third_party/clap-juce-extensions submodule update --init --depth 1
$env:JUCE_PATH = "D:\JUCE"     # one shared JUCE checkout; version must match juce-version.txt
cmake -S . -B build -T ClangCL     # Windows; elsewhere use -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -- /m   # from PowerShell
ctest --test-dir build -C Release --output-on-failure
```

## Status

| Module | Adapter | Test |
|---|---|---|
| Plaits (working title: Macro Oscillator) | Renders at native 48 kHz, MIDI note and gate in | Pitch and audibility smoke test |
| Macro Oscillator plugin (VST3, CLAP, Standalone) | Generic JUCE shell: params, MIDI notes, optional Aux output, latency, state | Host-style test at 44.1/48/96 kHz |
| (core) rate/block adapter | Any host rate and block size, sample-accurate notes, reports latency | Pitch, level, timing, block-size independence, filter response |

## Licence

Our own code: licence to be decided. JUCE itself is AGPLv3 or a paid commercial licence; see the backlog. Upstream code keeps its own MIT notices.
