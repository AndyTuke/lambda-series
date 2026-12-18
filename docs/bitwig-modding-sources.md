# Bitwig modding sources

Maintained by Roger (see `.claude/agents/researcher (Roger).md`). Last full sweep: not yet run. The list below was seeded on 2026-12-18 from sources already read for backlog #18; Roger checks and extends it.

## Watch list

| Source | What it is | Licence | Why it matters | Last checked | Status |
|---|---|---|---|---|---|
| [shaboogen-dev/Patchbay](https://github.com/shaboogen-dev/Patchbay) | Patchbay Mod Loader: patches Bitwig in memory at launch; map packs and releases | MIT (per repo notes) | The loader every λ-series device needs. 6.1.10 needs the separate map pack from the "maps" release | 2026-12-18 | Active; installed (BML 0.36.0-dev.17, map pack dev.15) |
| [shaboogen-dev/Mods](https://github.com/shaboogen-dev/Mods) | Mod ZIPs for Patchbay | not checked | Source of Framework: Nitro Devices and other frameworks | not yet | To check |
| [polarity/bitwig-devices-blueprint](https://github.com/polarity/bitwig-devices-blueprint) | Toolchain and demo device (Blueprint Gain) for building Nitro devices from source | Nitro AST tools MIT; document codec and Nitro bridge GPL-3.0-only | Our build base (backlog #18). No 6.1.10 profile upstream; ours is added locally | 2026-12-18 | Active |
| [polarity/bitwig-devices](https://github.com/polarity/bitwig-devices) | Polarity's finished devices and modulators (Key Quantizer, Gesture Loop, Step Sequencer, Chord Arp) | none stated: read for ideas, do not copy | Models for modulators, host clock and note input | 2026-12-18 | Active; licence question put to Polarity, reply pending |
| [mindbpsytrance-ctrl/macro-24](https://github.com/mindbpsytrance-ctrl/macro-24) | Plaits ported to a native Nitro device, checked against the C++ | not checked | The model for "port, then prove"; fast-math drift notes | 2026-12-18 | Linux 6.1.7 only |
| [polarity.me](https://polarity.me) | Polarity's blog and videos | n/a | Announcements and technique posts | not yet | To check |
| Bitwig user guide, modulators page: https://www.bitwig.com/userguide/latest/modulator | Official description of the built-in modulators | n/a | What native modulators do and which inputs they take | 2026-12-18 | Reference |
| KVR forum, Bitwig section: https://www.kvraudio.com/forum/ | Community discussion | n/a | Early reports of what works and breaks | not yet | To check |
| Bitwig community forum and release notes: https://www.bitwig.com | Official announcements | n/a | New Bitwig versions are new build targets | not yet | To check |

## Known, do not use

- [blakebratcher/bitwig-nitro-tools](https://github.com/blakebratcher/bitwig-nitro-tools): decrypts and decompiles Bitwig's own modules with keys from an install. Grey area under Bitwig's terms; never use it or commit its output.
- [zezic/bitwig-device-hacks](https://github.com/zezic/bitwig-device-hacks): archived 2017 MathX modulator hack, historical only.

## Gone

(none)

## Findings log

### 2026-12-18 (seed)
- [confirmed] Patchbay 0.36.0-dev.17 supports Bitwig up to 6.1.7; 6.1.10 needs the map pack `patchbay-map-windows-6.1.10-2.0.0-dev.15`. https://github.com/shaboogen-dev/Patchbay/releases
- [confirmed] The blueprint has no 6.1.10 profile; the 6.1.10 `libs.jar` hash equals the 6.1.7 one and only `bitwig.jar` differs. Added locally as profile `windows-x86_64-bitwig-6.1.10`; semantic probe not available for it (skipped with NITRO026).
- [untested] Nobody has shown a Windows 6.1.10 device build from the blueprint; Polarity's 6.1.10 builds were made on Apple Silicon (`docs/nitro-notes.md`).
