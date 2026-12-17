# stages: Segment Generator (working title)

**Status:** Built. Plugin: Segment Generator (VST3, CLAP).

- **What it is:** Stages' segment generator behind `lambda::Module`: six channels of envelope, LFO, portamento, sample and hold, delay, gate generator and audio-rate oscillator, chained into groups as on the hardware.
- **Origin:** digital-MIT. **Upstream source:** `third_party/eurorack/stages` (only `segment_generator.cc`, `resources.cc` and the tides2 ramp extractor are built).
- **Native rate:** 31.25 kHz, 8-sample blocks.

## Controls

Per channel (1 to 6): **type** (Ramp, Step, Hold, Alt), **loop**, **gate** (None, Note gate, Host clock), **level** (the slider) and **shape** (the knob). One **Division** for the host clock.

A channel with a gate starts a group. Each following channel with no gate is the next segment of that group, exactly as when only the first gate jack is patched on the hardware. A channel with no gate and no group before it runs alone (LFO, portamento, S&H). Alt is only available for a single-segment group; inside a group it acts as Ramp. Three or more segments, the first not looping and not Step, and the rest Step, make the upstream sequencer.

Defaults: channel 1 on the note gate and channels 2 to 6 chained after it, so a held key runs a six-segment envelope.

## Outputs

Six mono audio outputs (8 V full scale = 1.0) and six signed modulation outputs.

## Clocking

Each channel's gate can be a pulse train locked to the host beat position (Division from 8 bars to 1/16D; high for the first half of each cycle). It runs on at the tempo when the transport is stopped and is silent when the host gives no tempo. The note gate is a held key. See CLAUDE.md for the scheme shared by all clocked modules.

## Not yet

Retrigger while a key is held, one gate per MIDI note range, pitch tracking for Alt, audio inputs.
