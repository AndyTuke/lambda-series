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
| `rate_block` (lambda-core/test/rate_block_test.cc) | RateBlockAdapter at 44.1/48/88.2/96 kHz: pitch, level (±0.1 dB), note timing, block-size independence (bit-identical audio), filter response, pitch wheel passthrough, host beat position at each native block (any host rate and block size) | Pass 2026-12-17 |
| `plaits_smoke` (lambda-plaits/test) | Plaits renders finite, audible audio at the right pitch | Pass 2026-12-17 |
| `tides2_smoke` (lambda-tides2/test) | Tides 2 engine at 62.5 kHz: looping LFO 2 Hz and +12 semitones 4 Hz, audio range 440 Hz, MIDI note tracking, AD envelope triggers and returns to rest, AD silent until triggered; clocks: host tempo (rate, phase-lock to the beat position, runs while stopped, division change, fallback to Free) and MIDI note-on clock (ratio x1 and x2) | Pass 2026-12-17 |
| `stages_smoke` (lambda-stages/test) | Stages segment generator at 31.25 kHz: rest without a note, note-on fires an envelope that decays, free-running LFO, host-clock retriggers (1/4 and 1/8 at 120 bpm, none without a tempo), chained channels, Alt oscillator | Pass 2026-12-17 |
| `marbles_smoke` (lambda-marbles/test) | Marbles at 32 kHz: free clock 2 Hz and +12 semitones 4 Hz, T1 and T3 fire, X outputs in range and random, fixed seed repeats, locked one-step loop repeats, host tempo (1/4 every 0.5 s, 1/8, fallback), MIDI note clock | Pass 2026-12-17 |
| `plugin_shell` (lambda-shell/test/shell_test.cc) | The JUCE shell, driven like a host at 44.1/48/96 kHz: default buses, note plays at 440 Hz, latency reported, state save/restore, every parameter exposed under its stable id, sustain pedal, all-notes-off (via a recording module), pitch wheel, modulation outputs as pitch bend per channel and as CC pairs, host tempo and beat position reach the module | Pass 2026-12-17 |

| pluginval 2.0.0-beta3 on both VST3s, Macro Oscillator and Poly Slope Generator (strictness 5, in-process, GUI tests skipped) | Host-style validation: scan, state, automation, buses, 44.1 to 96 kHz | Pass 2026-12-17 |

## Static checks (`tests/scripts/`, run by the pre-commit hook)

| Script | Rule |
|---|---|
| `check-backlog.ps1` | Backlog structure, ordering, statuses, tally |
| `check-comment-refs.ps1` | No backlog numbers in source comments |
| `check-boundaries.ps1` | `lambda-core` and the module code in each `lambda-<module>` JUCE-free; no upstream names in plugin names or IDs |

## Manual smoke plan (needs Andy at a DAW)

- [ ] Macro Oscillator VST3 loads in Bitwig, Reaper and one more host
- [ ] CLAP loads in Bitwig and Reaper
- [ ] Modulation output reaches Bitwig modulators: see [docs/bitwig-modulation-test.md](docs/bitwig-modulation-test.md)
- [ ] Notes play, all knobs respond, engine choice changes the sound
- [ ] Host reports the plugin latency and compensates
- [ ] Project save and reload restores the sound
