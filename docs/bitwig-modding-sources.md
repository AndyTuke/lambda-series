# Bitwig modding sources

Maintained by Roger (see `.claude/agents/researcher (Roger).md`). Last full sweep: not yet run (targeted run on multi-output modulators 2026-12-18). The list below was seeded on 2026-12-18 from sources already read for backlog #18; Roger checks and extends it.

## Watch list

| Source | What it is | Licence | Why it matters | Last checked | Status |
|---|---|---|---|---|---|
| [shaboogen-dev/Patchbay](https://github.com/shaboogen-dev/Patchbay) | Patchbay Mod Loader: patches Bitwig in memory at launch; map packs and releases | MIT (per repo notes) | The loader every λ-series device needs. 6.1.10 needs the separate map pack from the "maps" release | 2026-12-18 | Active; installed (BML 0.36.0-dev.17, map pack dev.15) |
| [shaboogen-dev/Mods](https://github.com/shaboogen-dev/Mods) | Mod ZIPs for Patchbay (about 70 UI/workflow mods, no modulator mods seen) | MIT | Source of Framework: Nitro Devices and other frameworks | 2026-12-18 | Listing only; nothing on modulators |
| [polarity/bitwig-devices-blueprint](https://github.com/polarity/bitwig-devices-blueprint) | Toolchain and demo device (Blueprint Gain) for building Nitro devices from source | Nitro AST tools MIT; document codec and Nitro bridge GPL-3.0-only | Our build base (backlog #18). No 6.1.10 profile upstream; ours is added locally | 2026-12-18 | Active |
| [polarity/bitwig-devices](https://github.com/polarity/bitwig-devices) | Polarity's finished devices and modulators (Key Quantizer, Gesture Loop, Step Sequencer, Chord Arp) | none stated: read for ideas, do not copy | Models for modulators, host clock and note input. Only single-output modulators in it | 2026-12-18 | Active; licence question put to Polarity, reply pending |
| [mindbpsytrance-ctrl/macro-24](https://github.com/mindbpsytrance-ctrl/macro-24) | Plaits ported to a native Nitro device, checked against the C++ | GPL-3.0 | The model for "port, then prove"; fast-math drift notes | 2026-12-18 | Linux 6.1.7 only |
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
