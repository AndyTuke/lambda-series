# λ-series

Native Bitwig Studio modulators built on open-source Eurorack module DSP, by the Transwarp Development Project. They are written in Nitro, Bitwig's own device language, and load through [Patchbay Mod Loader](https://github.com/shaboogen-dev/Patchbay) and its Nitro Devices framework.

Free and as-is, never sold. Patchbay and these devices are not made, supported or endorsed by Bitwig GmbH.

## Products

| Device | What it is | Ported from | Status |
|---|---|---|---|
| **λ Ebb** | A function generator modulator with four related outputs. Attack-decay, looping and attack-release slopes, shaped by Shape, Slope, Smoothness and Shift. Runs free or synced to note values (8 bars to 1/32T, dotted and triplet included), and can be retriggered by notes. Full front panel in a pop-out window, with a live curve display and output meters. | Tides 2 | **0.1.0** ([download](../../releases/tag/ebb-v0.1.0)) |
| λ (name to come) | A random sequencer modulator: random gates and voltages, quantised to scales, with a loop memory ("déjà vu"). | Marbles | Planned |
| λ (name to come) | A segment generator modulator: envelopes, LFOs and step sequences built from linked segments. | Stages | Planned |

Each device is a port of the original module's open-source code, checked against it sample by sample before it ships.

## Download and install

Releases are on the [Releases](../../releases) page, one zip per device, each built for one Bitwig version and platform (currently Bitwig 6.1.10, Windows x64). Each zip's README.txt covers installation. In short: add the folder that holds the `.bwmodulator` file under Patchbay's **Tools → Device Folders**, then start Bitwig from Patchbay.

## Credit

The DSP is by **Emilie Gillet** and was released as open source by **Mutable Instruments** (MIT licence). The panel symbols are adapted from her panel designs (CC BY-SA 3.0). This project is independent and is not affiliated with or endorsed by Mutable Instruments. Details are in [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).

Devices are built with Polarity's [Device Blueprints](https://github.com/polarity/bitwig-devices-blueprint) toolchain and loaded by shaboogen's Patchbay. Thanks to both.

## Building from source

You need Polarity's Device Blueprints toolchain, set up against your own Bitwig installation (see its README). This repository contains none of Bitwig's files. Then:

- Build a device: run the workspace's `build.py` (for λ Ebb, `lambda-tides2/device/build.py`).
- Make a release zip: `python tools/release.py ebb <version>`. It rebuilds the device, runs the checks and writes the zip to `local/release/`.

| Path | What it is |
|---|---|
| `lambda-core` | Code shared by every device: the document builder, panel helpers, shaders, λ's own symbols. |
| `lambda-tides2` | λ Ebb: the C++ port, its Nitro DSP and the device build. |
| `lambda-probe` | Small test devices that answer one question about Bitwig each. |
| `third_party/eurorack` | Upstream source, pinned git submodule. Never edited. The reference every port is checked against. |
| `tools` | The release script, and helpers for reading upstream panel drawings. |
| `docs` | Module notes, Nitro and Patchbay findings, panel design specs. |

## History

Version 0.1.0 was a set of JUCE VST3/CLAP plugins. It is kept on the `archive/juce-v0.1.0` branch.

## Licence

λ-series is released under the **GNU Affero General Public License v3.0** (see [LICENSE](LICENSE)), Copyright (C) 2026 Transwarp Development Project. The upstream DSP keeps its own MIT notices, and the panel symbols their CC BY-SA 3.0 licence ([THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md)).
