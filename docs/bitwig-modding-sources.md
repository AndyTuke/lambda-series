# Bitwig modding sources

Maintained by Roger (see `.claude/agents/researcher (Roger).md`). Last full sweep: not yet run (targeted run on multi-output modulators 2026-12-18). The list below was seeded on 2026-12-18 from sources already read for backlog #18; Roger checks and extends it.

## Watch list

| Source | What it is | Licence | Why it matters | Last checked | Status |
|---|---|---|---|---|---|
| [shaboogen-dev/Patchbay](https://github.com/shaboogen-dev/Patchbay) | Patchbay Mod Loader: patches Bitwig in memory at launch; map packs and releases | MIT (per repo notes) | The loader every λ-series device needs. 6.1.10 needs the separate map pack from the "maps" release | 2026-12-18 | Active; installed (BML 0.36.0-dev.17, map pack dev.15) |
| [shaboogen-dev/Mods](https://github.com/shaboogen-dev/Mods) | Mod ZIPs for Patchbay (about 70 UI/workflow mods, no modulator mods seen) | MIT | Source of Framework: Nitro Devices and other frameworks | 2026-12-18 | Listing only; nothing on modulators |
| [polarity/bitwig-devices-blueprint](https://github.com/polarity/bitwig-devices-blueprint) | Toolchain and demo device (Blueprint Gain) for building Nitro devices from source | Nitro AST tools MIT; document codec and Nitro bridge GPL-3.0-only | Our build base (backlog #18). No 6.1.10 profile upstream; ours is added locally | 2026-12-18 | Active |
| [polarity/bitwig-devices](https://github.com/polarity/bitwig-devices) | Polarity's finished devices and modulators (Key Quantizer, Gesture Loop, Step Sequencer, Chord Arp) | none in repo. Polarity replied via Andy (2026-12-18): public, anything can be used or copied. Relayed, not a LICENSE file yet | Models for modulators, host clock and note input. Only single-output modulators in it. Structure read 2026-12-18, see `docs/modulator-structure.md` | 2026-12-18 | Active; permission by relayed reply, ask for a LICENSE file |
| [mindbpsytrance-ctrl/macro-24](https://github.com/mindbpsytrance-ctrl/macro-24) | Plaits ported to a native Nitro device, checked against the C++ | GPL-3.0 | The model for "port, then prove"; fast-math drift notes | 2026-12-18 | Linux 6.1.7 only |
| [pichenettes/eurorack](https://github.com/pichenettes/eurorack) (local pin `third_party/eurorack`, `f4cfa76`) | Upstream firmware for all the modules | STM32F code MIT (c) Emilie Gillet; hardware CC-BY-SA-3.0 | The reference for every port; Tides 2 brief at `docs/research/tides2.md` | 2026-12-18 | Read locally |
| [Mutable Instruments docs, Tides 2018](https://pichenettes.github.io/mutable-instruments-documentation/modules/tides_2018/manual/) | Official manual and module page | n/a | Panel behaviour for the Tides 2 brief | 2026-12-18 | Reference |
| [VCVRack/AudibleInstruments](https://github.com/VCVRack/AudibleInstruments) | VCV Rack wrapper of the upstream modules (`src/Tides2.cpp`) | Source GPL-3.0-or-later (c) Andrew Belt and contributors; panel art (c) Emilie Gillet by permission only | How the Tides 2 engine is wrapped; read only, do not copy | 2026-12-18 | Last push 2023-09-14 |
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

### 2026-12-18 (Tides 2 module brief)
- [confirmed] Tides 2 brief written: `docs/research/tides2.md` (code map, parameter mapping, four-output matrix per output mode, clocking, quirks, test plan, open questions). Source is the pinned `third_party/eurorack/tides2` (MIT, (c) 2017 Emilie Gillet) plus the official manual.
- [confirmed] The engine is float only, no runtime trig, tables total about 14,900 values (12,300 `int16` wavetable in 12 tables of 1025, two 1028-float fold tables, two 257-float pitch tables); native rate 62.5 kHz with 8-sample blocks (4 in the two half-rate output modes). `third_party/eurorack/tides2/resources.h`, `io_buffer.h`, `tides.cc`.
- [confirmed] Three rows of the control ratio table have a `q` that does not match the ratio's denominator (`poly_slope_generator.cc` lines 69, 77, 78); copy as is for reference checks, ask Andy before fixing.
- [confirmed] No existing Bitwig, Nitro or Grid port of Tides 2 found (web and GitHub searches, 2026-12-18). Existing software port: VCV Rack Audible Instruments, GPL-3.0-or-later source, panel art by permission only. https://github.com/VCVRack/AudibleInstruments
- [untested] Open on the Bitwig side, listed in the brief: modulator process rate, large constant tables in a Nitro core, note event timing, transport values while stopped, exact float equality under fast-math, recall of four arrows.

### 2026-12-18 (modulator document structure)
- [confirmed] Permission to read polarity/bitwig-devices source rests on Polarity's reply relayed by Andy on 2026-12-18; the repo still has no LICENSE file. Ban on reading its source lifted by Claude's instruction. Full write-up: `docs/modulator-structure.md`.
- [confirmed] Modulator root is class 1735 `modulator_contents`; its output is a mapping-source component (class 1929) with one inport connection from a Nitro core output, and a mapping panel item (1717) binds to it by `data_model#6220`. `proxy_out_ports` is empty. https://github.com/polarity/bitwig-devices/blob/24efdf1c1a3d26181ca8b63567ad76681641d61c/devices/common/modulator.py (lines 98-231)
- [confirmed] Key Quantizer wires a transport component (class 1839) into the Nitro core; outport 15 carries the key-signature hash. No other transport outport is documented. https://github.com/polarity/bitwig-devices/blob/24efdf1c1a3d26181ca8b63567ad76681641d61c/modulators/key-quantizer/build.py (lines 98-113)
- [confirmed] Neither Polarity modulator has more than one mapping item or source; the root declares six proxy input ports (one audio, two note, three of class 219) that neither wires up. Multi-arrow and note input remain untested. Same files.
- [confirmed] Blueprint scripts encode the 17x17 Main panel (PANEL016), 5x3 mapping minimum (PANEL017), document version <= 202 and root scheduling; none limits the number of mapping items. https://github.com/polarity/bitwig-devices-blueprint/blob/main/scripts/document_lints.py
- [confirmed] Patchbay docs (frameworks.md, custom-device-registrar README) describe loading `.bwmodulator` files only, nothing on structure. https://github.com/shaboogen-dev/Patchbay
- [confirmed] Polarity's 6.1.10 README says Windows 6.1.10 was not tested for these files; Gesture Loop rev 3 recall was confirmed on Windows 6.1.7. https://github.com/polarity/bitwig-devices/blob/main/Bitwig-6.1.10/README.md
- [reported] The document codec's name tables (GPL-3.0-only) say they were extracted from a "Research" parser snapshot, i.e. derived from analysis of Bitwig. Only IDs and plain names were used. https://github.com/polarity/bitwig-devices-blueprint/blob/main/tools/document_codec/README.md
- Gap: no licensed source shows several mapping sources in one modulator, modulator note input, or beat/tempo transport outputs. Experiments proposed in `docs/modulator-structure.md`.

### 2026-12-18 (multi-output modulators)
- [confirmed] Built-in Bitwig modulators with several outputs exist: Macro-4, Select-4, XY, Vector-4, Vector-8, Buttons (2), Globals (3), Expressions (4), Channel-16, Pitch-12, ParSeq-8 (8), Voice Control (16). Each output has its own mapping button on the panel. So the host supports many outputs per modulator. https://www.bitwig.com/userguide/latest/modulator , https://www.bitwig.com/userguide/latest/the_unified_modulation_system/
- [confirmed] Built-in modulators read notes (Expressions, Pitch-12, Channel-16, Note Sidechain, Note Counter, Segments) and transport/beat (Beat LFO, Steps in Transport mode, Sample and Hold Sync, Globals Play). Grid modules Note In, Transport Playing and Globals exist. Relevance: input from notes and transport is possible for Bitwig's own modulators; whether a third-party Nitro modulator document can reach them is untested. https://www.bitwig.com/userguide/latest/grid_modules
- [confirmed] Grid module "Modulator Out" is described in one line ("makes incoming signals available as a modulator signal"); the guide does not say whether several can sit in one Grid. Reported (search summary, not read in a thread) that Modulator Out is mono and stereo needs two instances. Untested whether a Grid device holding two Modulator Out modules gives two mapping arrows. https://www.bitwig.com/userguide/latest/grid_modules
- [confirmed] The blueprint treats the mapping arrow as a panel item (class 1717, minimum 5x3 grid units) on a 17x17 modulator main panel; its lints and `modulator_preflight.py` do not limit the count of mapping items, and AUTHORING.md says only "check ... mapping-button bounds ... and the actual mapping behavior in Bitwig". No multi-output example exists in the blueprint. https://github.com/polarity/bitwig-devices-blueprint/blob/main/scripts/document_lints.py , https://github.com/polarity/bitwig-devices-blueprint/blob/main/docs/AUTHORING.md
- [confirmed] polarity/bitwig-devices has only two modulators, Gesture Loop and Key Quantizer, each with one mapping output. Key Quantizer is polyphonic (one output per voice, still one arrow); that shows per-voice outputs work, not multiple arrows. Its README says Windows 6.1.10 is untested for the modulators. https://github.com/polarity/bitwig-devices/blob/main/Bitwig-6.1.10/README.md
- [confirmed] Nothing found in Patchbay issues, shaboogen-dev/Mods, macro-24 or the KVR/Bitwig web searches on a community multi-output Nitro modulator. Searches (standard mode, 3 queries) returned only Bitwig documentation. Gap: no one has shown it.
- [untested] Test that settles it: take the Gesture Loop or Key Quantizer .nitro/document source, add a second mapping panel item bound to a second Modulator Out (or compare how Bitwig's Macro-4 is stored if a legal, non-decompiled example exists), build, insert in Bitwig 6.1.10, and see whether two arrows appear and map independently. Cheaper in-app check first: in a Bitwig Grid device, add two Modulator Out modules and see if the device shows two mapping arrows.
- Patchbay releases checked: latest tags maps (2026-12-04), 0.36.0-dev.17 (2026-11-20); no change since the seed. polarity/bitwig-devices last commit 2026-12-15 (6.1.10 collection).

### 2026-12-18 (seed)
- [confirmed] Patchbay 0.36.0-dev.17 supports Bitwig up to 6.1.7; 6.1.10 needs the map pack `patchbay-map-windows-6.1.10-2.0.0-dev.15`. https://github.com/shaboogen-dev/Patchbay/releases
- [confirmed] The blueprint has no 6.1.10 profile; the 6.1.10 `libs.jar` hash equals the 6.1.7 one and only `bitwig.jar` differs. Added locally as profile `windows-x86_64-bitwig-6.1.10`; semantic probe not available for it (skipped with NITRO026).
- [untested] Nobody has shown a Windows 6.1.10 device build from the blueprint; Polarity's 6.1.10 builds were made on Apple Silicon (`docs/nitro-notes.md`).
