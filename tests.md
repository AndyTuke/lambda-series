# Tests

Pass/fail status lives here, not in the backlog. Run everything with:

```
cmake -S . -B build -T ClangCL
cmake --build build --config Release -- /m       # from the PowerShell tool
ctest --test-dir build -C Release --output-on-failure
```

## C++ tests

| Test | What it proves | Status |
|---|---|---|
| `rate_block` (core/test/rate_block_test.cc) | RateBlockAdapter at 44.1/48/88.2/96 kHz: pitch, level (±0.1 dB), note timing, block-size independence (bit-identical audio), filter response, pitch wheel passthrough | Pass 2026-12-17 |
| `plaits_smoke` (adapters/plaits/test) | Plaits renders finite, audible audio at the right pitch | Pass 2026-12-17 |
| `plugin_shell` (plugin/test/shell_test.cc) | The JUCE shell, driven like a host at 44.1/48/96 kHz: default buses, note plays at 440 Hz, latency reported, state save/restore, every parameter exposed under its stable id, sustain pedal, all-notes-off (via a recording module), pitch wheel | Pass 2026-12-17 |

| pluginval 2.0.0-beta3 on the VST3 (strictness 5, in-process, GUI tests skipped) | Host-style validation: scan, state, automation, buses, 44.1 to 96 kHz | Pass 2026-12-17 |

## Static checks (`tests/scripts/`, run by the pre-commit hook)

| Script | Rule |
|---|---|
| `check-backlog.ps1` | Backlog structure, ordering, statuses, tally |
| `check-comment-refs.ps1` | No backlog numbers in source comments |
| `check-boundaries.ps1` | `core/` and `adapters/` JUCE-free; no upstream names in plugin names or IDs |

## Manual smoke plan (needs Andy at a DAW)

- [ ] Macro Oscillator VST3 loads in Bitwig, Reaper and one more host
- [ ] CLAP loads in Bitwig and Reaper
- [ ] Notes play, all knobs respond, engine choice changes the sound
- [ ] Host reports the plugin latency and compensates
- [ ] Project save and reload restores the sound
- [ ] Standalone app opens and plays from a MIDI keyboard
