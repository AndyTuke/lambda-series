# λ-series

Native Bitwig Studio devices and modulators built on open-source Eurorack module DSP, by the Transwarp Development Project. They are written in Nitro, Bitwig's own device language, and load through the community [Patchbay Mod Loader](https://github.com/shaboogen-dev/Patchbay) and its Nitro Devices framework.

Free and as-is, never sold. Patchbay and these devices are not made, supported or endorsed by Bitwig GmbH.

## Credit

The DSP in this project is by **Emilie Gillet** and was released as open source by **Mutable Instruments**. Each device is a port of her original module code (MIT licence). This project is independent and is not affiliated with or endorsed by Mutable Instruments. Details are in [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).

## Plan

| Module (upstream) | Bitwig form | Status |
|---|---|---|
| Tides 2 | Modulator | Planned |
| Marbles | Modulator | Planned |
| Stages | Modulator | Planned |

Details and design notes per module: [docs/modules.md](docs/modules.md). Work order: [backlog.md](backlog.md).

## Layout

| Path | What it is |
|---|---|
| `lambda-core` | Code shared by every device: the document builder, panel helpers, shaders. |
| `lambda-tides2` | λ Ebb: the C++ port, its Nitro DSP and the device build. |
| `lambda-probe` | Small test devices that answer one question about Bitwig each. |
| `third_party/eurorack` | Upstream source, pinned git submodule. Never edited. The reference every port is checked against. |
| `tools/panel_holes.py` | Reads control positions (mm) from an upstream panel drawing, for laying out device panels. |
| `tests/scripts` | Static checks run before each commit. |
| `docs` | Module notes, unscheduled ideas, working pace. |

Devices are built with Polarity's [Device Blueprints](https://github.com/polarity/bitwig-devices-blueprint) toolchain.

## History

Version 0.1.0 was a set of JUCE VST3/CLAP plugins (Plaits, Tides 2, Stages, Marbles). It is kept on the `archive/juce-v0.1.0` branch.

## Licence

λ-series is released under the **GNU Affero General Public License v3.0** (see [LICENSE](LICENSE)), Copyright (C) 2026 Transwarp Development Project. The upstream DSP keeps its own MIT notices ([THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md)); MIT code is compatible with AGPLv3.
