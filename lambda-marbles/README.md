# lambda-marbles: Random Sampler (working title)

**Status:** Built. Plugin: Random Sampler (VST3, CLAP).

- **Origin:** digital-MIT. **Upstream source:** `third_party/eurorack/marbles`.
- **Native rate:** 32 kHz, 5-sample blocks.
- **What it is:** Marbles' random generators behind `lambda::Module`: a T section (three random gates, six models: complementary Bernoulli, clusters, drums, independent Bernoulli, divider, three states) and an X/Y section (three random voltages X1 to X3 and Y, with a scale, spread, bias, steps and Deja vu looping).
- **Outputs:** seven mono audio outputs (T1 to T3 gates 0 or 1; X1 to X3 and Y volts / 5) and seven signed modulation outputs.
- **Clocking:** Free (the Rate knob), Host tempo (a pulse train locked to the beat position at the Division; the Rate knob then picks a ratio) or MIDI notes (each note-on is a clock pulse). X and Y follow T1+T2+T3, or just one of them.
- **Randomness:** seeded the same way every time, so a project plays back alike.
- **Scales:** the six presets are copied into `scales.h` (the upstream file that holds them also holds flash storage for the hardware).
- **Not yet:** user scales and the scale recorder, register (note input) mode, reset input, seed control.
