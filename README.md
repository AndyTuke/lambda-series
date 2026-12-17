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
| `lambda-core`, `lambda-shell` | The module interface and rate adapter (no JUCE); the generic JUCE plugin shell. |
| `lambda-<module>` | One folder per product, as in mu: the adapter around the upstream DSP, its smoke test and its plugin. |
| `docs/modules.md` | Roadmap for every upstream module (digital, GPL and analogue), with a placeholder each under `planned/`. New products start from `tools/adapter_template` with `tools/new_adapter.py`. |
| `plugin` | The JUCE shell (generic `ModuleProcessor`) and one plugin target per product: VST3 and CLAP. JUCE lives only here. |

Not built yet: custom editors, and plugins for further modules (see [docs/modules.md](docs/modules.md)). See [backlog.md](backlog.md).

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
| Poly Slope Generator plugin (VST3, CLAP) | Tides 2 engine: 4 outputs as audio and as signed modulation (pitch bend per channel or CC pairs), MIDI gate and pitch | Smoke test of rate, pitch and envelope behaviour |
| Segment Generator plugin (VST3, CLAP) | Stages engine: 6 envelope / LFO / step channels, each an audio and a signed modulation output; gates from held notes or host tempo | Smoke test of gates, groups and clocking |
| Macro Oscillator plugin (VST3, CLAP) | Generic JUCE shell: params, MIDI notes, optional Aux output, latency, state | Host-style test at 44.1/48/96 kHz |
| (core) rate/block adapter | Any host rate and block size, sample-accurate notes, reports latency | Pitch, level, timing, block-size independence, filter response |

## Licence

λ-series is released under the **GNU Affero General Public License v3.0** (see [LICENSE](LICENSE)), Copyright (C) 2026 Transwarp Development Project. This follows from using JUCE under its AGPLv3 option rather than a paid commercial licence: the plugins must be AGPLv3 and their source made available to anyone who receives them. The upstream DSP keeps its own MIT notices ([THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md)); MIT code is compatible with AGPLv3.

