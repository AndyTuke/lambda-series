# Closed issues

Closed rows, highest number first. Never read this file whole once it grows: grep it. The `backlog-steward` moves a row here from [backlog.md](backlog.md) when it closes.

## ✅ Closed

| # | Description | Status | Closed Build |
|---|---|---|---|
| 3 | **[plugin/midi] All-notes-off, sustain pedal and pitch bend.** Logged by Claude · The shell now tracks held keys and sends plain note on/off to modules: sustain (CC64) holds releases, all-notes-off/all-sound-off end every note, repeated note-offs are ignored. The pitch wheel (±2 semitones) reaches modules through ProcessBlock::pitchBendSemitones; Plaits applies it. Tested in plugin_shell and rate_block. | ✅ Closed | v0.1.0 |
| 0 | **[bootstrap] Plugin shell, rate/block adapter and working practices.** Logged by Claude · Generic JUCE shell (VST3, CLAP, Standalone) for the Plaits module; RateBlockAdapter with tests; clang-cl build; mu-style backlog, hooks and commands. Host-style test passes at 44.1/48/96 kHz. | ✅ Closed | v0.1.0 |
