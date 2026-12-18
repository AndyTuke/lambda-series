# Module notes

Each target becomes a native Bitwig device in `lambda-<module>/`, ported to Nitro from the upstream code in `third_party/eurorack` and checked against it. The notes below carry over the decisions made for the JUCE versions (0.1.0, on the `archive/juce-v0.1.0` branch); Bitwig details are settled as each device is built.

**Order (Andy, 2026-12-18):** Tides 2, Marbles, Stages. Other modules are not planned for now.

## Tides 2 (`tides2`)

**Device name (Andy, 2026-12-18):** λ Ebb (Greek lambda, then Ebb). First version: Low and Medium ranges only; Free mode idles until gated, with the gate defaulting to Notes. Research brief: [research/tides2.md](research/tides2.md).

- **What it is:** the 2018 slope generator: four outputs (envelope, LFO or oscillator) with ramp modes AD, looping and AR, four output modes and three ranges.
- **Native rate:** 62.5 kHz, 8-sample blocks.
- **Controls carried over:** range, ramp mode, output mode, frequency, slope, shape (with the front-panel taper), smoothness, shift; gate from notes; optional pitch tracking.
- **Clocking:** Free, Host tempo or Notes (CLAUDE.md). The note clock feeds the upstream ramp extractor, with Frequency choosing the ratio.
- **Bitwig form:** a modulator. Open question: a modulator has one output, so the four outputs may need four modulators, a channel select, or a device with four modulation outputs.
- **Later:** the original Tides as a mode; notes retriggering the cycle while synced.

## Marbles (`marbles`)

- **What it is:** random gates (T section: three gates, six models: complementary Bernoulli, clusters, drums, independent Bernoulli, divider, three states) and random voltages (X1 to X3 and Y, with scale, spread, bias, steps and Deja vu looping).
- **Native rate:** 32 kHz, 5-sample blocks.
- **Clocking:** Free (Rate knob), Host tempo (Rate then picks a ratio) or Notes. X and Y follow T1+T2+T3, or one of them.
- **Randomness:** seeded the same way every time, so a project plays back alike.
- **Scales:** the six presets (the upstream file that holds them also holds hardware flash storage, so copy only the tables).
- **Bitwig form:** a modulator (X or Y voltages); the gates may suit a Note FX that outputs notes. Same multi-output question as Tides 2.
- **Later:** user scales and the scale recorder, register (note input) mode, reset, seed control.

## Stages (`stages`)

- **What it is:** six channels of envelope, LFO, portamento, sample and hold, delay, gate generator and audio-rate oscillator, chained into groups as on the hardware. Only `segment_generator.cc`, `resources.cc` and the Tides 2 ramp extractor are needed.
- **Native rate:** 31.25 kHz, 8-sample blocks.
- **Controls:** per channel: type (Ramp, Step, Hold, Alt), loop, gate (None, Note gate, Host clock), level (slider) and shape (knob). One Division for the host clock.
- **Grouping:** a channel with a gate starts a group; following channels with no gate are its next segments, as when only the first gate jack is patched. Alt only for a single-segment group. Three or more segments, the first not looping and not Step and the rest Step, make the upstream sequencer.
- **Defaults:** channel 1 on the note gate, channels 2 to 6 chained after it, so a held key runs a six-segment envelope.
- **Host clock gate:** a pulse train locked to the beat position (8 bars to 1/16D; high for the first half of each cycle), running on while stopped.
- **Bitwig form:** a modulator; six outputs raise the same multi-output question.
- **Later:** retrigger while a key is held, one gate per note range, pitch tracking for Alt.

## Other modules

Every upstream module was listed with its type and origin in the 0.1.0 roadmap (`docs/modules.md` on the archive branch): further modulators (Peaks, Streams, Frames), sound sources and effects, the GPLv3 AVR modules and circuit models of the analogue modules. None are planned for the Bitwig version yet; ask Andy before adding one. Plaits already exists as a native Bitwig device by another author (Macro 24).

## Product names

Working titles may use the upstream names in folders, files and credits only; never in a device's display name, ID or marketing (CLAUDE.md).
