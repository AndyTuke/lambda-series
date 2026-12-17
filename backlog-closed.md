# Closed issues

Closed rows, highest number first. Never read this file whole once it grows: grep it. The `backlog-steward` moves a row here from [backlog.md](backlog.md) when it closes.

## ✅ Closed

| # | Description | Status | Closed Build |
|---|---|---|---|
| 13 | **[modules] Roadmap, placeholders and adapter template.** Logged by Claude · docs/modules.md lists every upstream module with type, origin (MIT, GPLv3 or analogue) and plan; each has a placeholder folder; adapters/_template plus tools/new_adapter.py create a working silent adapter (tested). | ✅ Closed | v0.1.0 |
| 12 | **[modules/tides2] Poly Slope Generator (Tides 2) adapter and plugin.** Logged by Claude · Tides 2 engine at its native 62.5 kHz via the rate/block adapter: range, ramp mode, output mode, frequency, slope, shape (with the front-panel taper), smoothness, shift, MIDI gate and optional pitch tracking, four outputs as audio and as signed modulation outputs; starts at rest. Smoke test: LFO 2.00 Hz and 4.00 Hz, audio range 440.0 Hz, note 60 at 261.7 Hz, AD trigger and rest. VST3 and CLAP built. | ✅ Closed | v0.1.0 |
| 11 | **[plugin/validation] pluginval on the VST3.** Logged by Claude · pluginval (strictness 5, in-process, no GUI tests) passes on Macro Oscillator.vst3: scan, state, automation, parameters, buses, 44.1 to 96 kHz at block sizes 64 to 1024. The VST3 SDK validator and GUI tests were not run. | ✅ Closed | v0.1.0 |
| 3 | **[plugin/midi] All-notes-off, sustain pedal and pitch bend.** Logged by Claude · The shell now tracks held keys and sends plain note on/off to modules: sustain (CC64) holds releases, all-notes-off/all-sound-off end every note, repeated note-offs are ignored. The pitch wheel (±2 semitones) reaches modules through ProcessBlock::pitchBendSemitones; Plaits applies it. Tested in plugin_shell and rate_block. | ✅ Closed | v0.1.0 |
| 2 | **[licence] JUCE licence route.** Logged by Claude · Decided by Andy 2026-12-17: no paid JUCE licence, so JUCE is used under AGPLv3 and the project is AGPLv3 (LICENSE, README, THIRD_PARTY_LICENSES, CLAUDE.md updated). Follow-up on #14. | ✅ Closed | v0.1.0 |
| 0 | **[bootstrap] Plugin shell, rate/block adapter and working practices.** Logged by Claude · Generic JUCE shell (VST3, CLAP, Standalone) for the Plaits module; RateBlockAdapter with tests; clang-cl build; mu-style backlog, hooks and commands. Host-style test passes at 44.1/48/96 kHz. | ✅ Closed | v0.1.0 |
