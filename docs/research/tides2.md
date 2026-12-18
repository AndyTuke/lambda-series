# Tides 2: module brief

Written by Roger, 2026-12-18, for the Nitro port (backlog #19). Target: Windows x64, Bitwig 6.1.10, Patchbay BML 0.36.0-dev.17. Research only: nothing was built, run or downloaded; no Bitwig file was opened.

**Tags used.** `[V]` verified in the pinned source or a primary page (file and line given). `[I]` inferred from the source, not shown to be true. `[U]` untested on our target (Bitwig 6.1.10 / Nitro). Upstream pin: `third_party/eurorack` at `f4cfa76` (local HEAD). All paths below are under `third_party/eurorack/` unless stated.

Upstream names appear here as research. A device's display name, ID and marketing must not use them (CLAUDE.md).

---

## 1. What it is and what it does

**Sources:** the official manual (https://pichenettes.github.io/mutable-instruments-documentation/modules/tides_2018/manual/) and module page (https://pichenettes.github.io/mutable-instruments-documentation/modules/tides_2018/), both read 2026-12-18; the code is the final authority where they differ.

Idea: a voltage rises (flow) then returns (ebb). Cyclic = LFO or oscillator; one-shot, triggered = envelope. Four outputs derived from one "slope generator". 14 HP, STM32F373, 32-bit float DSP, 14-bit DAC at 62.5 kHz (31.25 kHz in two output modes).

### Switches (3, each cycles on press)

| Switch | Values (code) | Source |
|---|---|---|
| RAMP MODE | 0 AD (one-shot unipolar attack/decay), 1 LOOPING (cyclic, bipolar), 2 AR (one-shot, gate held = sustain) | `tides2/ramp_generator.h:43-48`, `ui.cc:186-188` [V] |
| RANGE | 0 Low (centre 0.125 Hz: about 2 min to 2 Hz), 1 Medium (centre 2 Hz: 0.125 to 32 Hz), 2 High/audio (centre 130.81 Hz: about 8 Hz to 2 kHz) | `tides.cc:102-106`, `ui.cc:189-191`; ranges from module page [V] |
| OUTPUT MODE (the button next to Shift) | 0 Gates, 1 Amplitude, 2 Slope/Phase, 3 Frequency | `ramp_generator.h:50-56`, `ui.cc:192-193` [V] |

Range 0 and 1 are the "control" code path, range 2 the "audio" path (`tides.cc:144`) [V]. Defaults on a fresh chip: ramp mode 1 (looping), range 2 (audio), output mode 0 (gates) (`settings.cc:68-70`) [V].

### Knobs, each with a CV jack and an attenuverter

Frequency (with V/OCT and FM jacks), Shape, Slope, Smoothness, Shift/Level. Five knobs plus five attenuverters. In Bitwig the attenuverter is Bitwig's own modulation amount, so we keep only the five knobs (CLAUDE.md: every CV-capable control is a modulation target).

- **Frequency:** plus or minus 4 octaves around the range centre. In AD and AR the manual says clockwise = faster. With a clock patched it picks a ratio instead (section 4).
- **Shape:** curvature of the rising and falling segments (linear, exponential, sine, and more). In the audio range it picks a different, more timbral set of shapes.
- **Slope:** ratio of rise to fall time. In the audio range it is linear and acts as pulse width.
- **Smoothness:** below centre a 2-pole low-pass smooths the output; above centre a wavefolder adds kinks. One control, centre = neither.
- **Shift/Level:** meaning depends on output mode (below).

Shape and Smoothness amounts are attenuated at high frequencies to reduce aliasing (`Tame`, section 5).

### Jacks

V/OCT, FM, four CVs (Shape, Slope, Smoothness, Shift), TRIG/GATE, CLOCK, four outputs. CV and gate details in sections 3 and 4.

### Behaviour by ramp mode (manual and code agree)

- **AD:** a trigger resets the phase to 0 and runs one full attack/decay, whatever the trigger length. [V] `ramp_generator.h:110-124`.
- **LOOPING:** a trigger resets the phase to the start of the rising part (and the ratio set). Runs forever otherwise. [V] `ramp_generator.h:154-221`.
- **AR:** gate high ramps the attack part up to the half-way point (peak) and holds; gate low releases. It follows a gate like an ADSR with no decay and full sustain. [V] `ramp_generator.h:126-152`.

### The four output modes (what each output does)

Units are the hardware's volts as the code computes them (DAC calibration is `code = level * -4032.9 + 32768`, `settings.cc:45-46`, so one float unit is one volt) [V]. AD and AR give 0 to +8 V, LOOPING gives plus or minus 5 V, gate outputs are 0 or 8 V. `Fold()` and `Scale()` set these scales (`poly_slope_generator.h:369-394`) [V].

Notation: *S* = the shaped slope = waveshaper table (Shape) of the ramp shaper output, then fold (Smoothness above centre), then the filter (Smoothness below centre). *sh* = the Shift parameter as plus or minus 1 (`2*shift-1`, `poly_slope_generator.h:233-234`).

**Mode 0, Gates** (rendered at 62.5 kHz) `poly_slope_generator.h:287-303`:

| Out | Signal |
|---|---|
| 1 | *S* x sh (Shift = level and polarity; centre = off) [V] |
| 2 | The raw (unshaped) slope: the asymmetric triangle (AD/AR/control loop) or the band-limited slope (audio loop), scaled by `Scale`. Not filtered, not folded [V] |
| 3 | EOA, end-of-attack gate, 0 or 8 V. AD/control loop: high while phase >= pw. AR: high when phase >= 0.5. Audio loop: band-limited pulse [V]. In AD it stays high after the envelope ends, until the next trigger [V, `ramp_shaper.h:101-110`] |
| 4 | EOR, end-of-release. AD/AR: high when phase >= 1 (so high while idle). Looping: a short start-of-cycle pulse, width min(0.5, 96 x frequency) [V, `ramp_shaper.h:112-124`] |

Only output 1 goes through the smoothing filter in this mode (`poly_slope_generator.h:202,208-209`) [V].

**Mode 1, Amplitude** (62.5 kHz) `poly_slope_generator.h:304-320`: one slope *S* (sign taken from Shift) is shared out to four outputs by a position pointer `idx = |sh| x 5.1`. Out *j* (1 to 4) = *S* x gain_j, gain_j = max(1 - |j - idx|, 0), and in the audio range gain x (2 - gain) (a rounder crossfade). So Shift picks which output gets the signal, crossfading between neighbours; at Shift centre (idx 0) and at the very ends (idx > 4.98) all four are silent; negative Shift inverts the polarity [V]. The filter runs on all four (`poly_slope_generator.h:202-211`) [V].

**Mode 2, Slope/Phase** (31.25 kHz, 4-sample blocks) `poly_slope_generator.h:321-336`: out *j* = fold(table(Slope(...))) with a per-channel offset that grows with Shift:
- AD: one ramp, four outputs with different slope (pw) per channel: `pw_j = pw + (sh>0 ? 1-pw : pw) x sh/3 x j`. Phase shift is ignored in AD (`ramp_shaper.h:88-89`) [V].
- AR: four independent ramps, each with its own pw_j (`ramp_generator.h:264-271` and `ramp_generator.h:106-108`) [V].
- LOOPING: one ramp, phase offset of channel *j* = minus j x step, step = sh/3 (audio) or sh/4 (control) of a cycle [V].
All four go through the filter with the shared cycle frequency [V].

**Mode 3, Frequency** (31.25 kHz): four independent ramps, out 1 at the base frequency and outs 2 to 4 at ratios from a 21-row table chosen by Shift: `control_ratio_table_` (Low/Medium) and `audio_ratio_table_` (High). Row 10 is unison; rows 0 to 9 go down, 11 to 20 go up. Audio rows are musical (just intonation: CDEG, CGDA, and so on) and control rows are rhythmic [V, `poly_slope_generator.cc:34-85`, `poly_slope_generator.h:337-350`]. Each channel has its own filter frequency. A hysteresis quantiser (21 steps, hysteresis 0.05) picks the row, `poly_slope_generator.h:113,240-247` [V].

Do not change the half-rate modes' meaning: they run at half the sample rate only to save CPU; the Hz of the output is unchanged, because frequency is doubled for half-rate (`tides.cc:198-200`) [V].

---

## 2. The upstream code map

Native rate 62,500 Hz, block of 8 samples (`tides2/io_buffer.h:40,46`); in modes 2 and 3 the work is done on 4 samples and each result written twice (`tides.cc:165-169,223-229`) [V]. Everything is `float`; the only integers are counters and the wavetable (`int16_t`). No fixed-point DSP, no assembly in the DSP path (`Sqrt`/`Clip16` in stmlib use ARM asm but Tides 2 does not use them) [V by reading; grep of `tides2/` for `Clip16|Sqrt` not run, so [I]].

### Port order (suggested), with what to copy

| # | File and symbols | What it holds | Notes for Nitro |
|---|---|---|---|
| 1 | `tides2/resources/lookup_tables.py`, `tides2/resources.cc/.h` | Tables: `lut_wavetable` (12 tables of 1025 `int16`, 12,300 values), `lut_bipolar_fold`, `lut_unipolar_fold` (1028 floats each), `lut_sine` (1281 floats, used only by `factory_test.cc:88`: **drop**) | Wavetable is 5 audio-rate tables (inverse tan, inverse sin, linear, sin, bump) then 7 control-rate tables (log, log flipped, inverse sin, linear, sin, expo flipped, expo), each 1025 entries (`lookup_tables.py:53-109`, `resources.h:52-60`) [V]. The control tables are symmetric (they already contain rise and fall). Copy the numbers from `resources.cc`; use `lookup_tables.py` only to understand and to regenerate and check them |
| 2 | `stmlib/dsp/units.h:40-46` + `units.cc` | `SemitonesToRatio`: two lookup tables of 257 floats | Or replace by `2^(x/12)` if Nitro has a fast exp2 and the error is acceptable; `[I]` |
| 3 | `tides2/ramp_shaper.h` | `RampShaper` (SkewedRamp, BandLimitedSlope, BandLimitedPulse, EOA, EOR) and `RampWaveshaper` (table read, 2-D interpolation, AR breakpoint) | 4 shapers + 4 waveshapers, 2 and 3 floats each. `ThisBlepSample` etc. from `stmlib/dsp/polyblep.h` (pure polynomials) |
| 4 | `tides2/ramp_generator.h` | `RampGenerator::Step<ramp_mode, output_mode, range, use_ramp>`: the phase engine for AD, AR, Looping, with the rational-ratio lock (`ratio_`, `next_ratio_`, `wrap_counter_`, `master_phase_`) | Template with 3 x 4 x 2 x 2 variants; port as one function with runtime branches (or generate variants), `[I]` |
| 5 | `tides2/poly_slope_generator.h/.cc` | `Render` (top-level parameter conditioning), `RenderInternal` (per-sample loop and the four output modes), `Filter` (two cascaded one-pole low-pass per channel), `Fold`, `Scale`, `Tame`, the two ratio tables | Skip `INSTANTIATE*` and `IN_RAM` (compile-time dispatch and RAM placement) |
| 6 | `tides2/cv_reader.cc` + `cv_reader_channel.h` | Control mapping only (see section 3). Drop the ADC, calibration and smoothing constants as hardware-specific | |
| 7 | `tides2/tides.cc` `Process()` and `kRoot`, `kRatios` | Glue: frequency from range and transposition, the clock-ratio table (20 entries), when the ramp extractor is used | |
| 8 | `tides2/ramp/ramp_extractor.cc/.h`, `ramp/ratio.h` | Ramp extractor for the **Notes** clock source only (section 4) | Port last. Host tempo does not need it |

### Dropped (hardware-only)

`drivers/*` (ADC, DAC, GPIO, LEDs, switches, system, debug), `bootloader/`, `factory_test.cc/.h`, `ui.cc/.h` (LED colours, long-press calibration, colour-blind mode), `settings.cc/.h` (flash storage, DAC and ADC calibration; keep only the default values for reference), `io_buffer.h` (double buffering; keep `kSampleRate`, `kBlockSize`), `cv_adc`, `pots_adc`, `gate_inputs.cc` (normalisation probe that detects whether a jack is patched; replaced by our source selectors), `hardware_design/`, makefiles. Whole files confirmed hardware-only by reading `tides.cc`, `ui.cc`, `settings.cc`, `gate_inputs.cc`, `cv_reader*.cc` [V].

### Per-sample behaviour that must be kept

- **Block-wise parameter ramps.** Each of frequency, pw, shift, shape and fold is interpolated linearly across the 8-sample block (`ParameterInterpolator`, `poly_slope_generator.h:231-238`) [V]. For the proof run, keep an 8-sample block parameter update; for release a per-sample one-pole smoother is fine `[I]`.
- **Table lookup** (`ramp_shaper.h:215-252`): index = 1024 x input; **`ws_index_integral &= 1023`** (line 222) means that input exactly 1.0 reads entry 0. For AD this is what returns the envelope to 0 at the end (`SkewedRamp` reaches exactly 1.0 and `std::min(phase,1.0)` makes it exact) [V that the mask exists; the "relied on" reading is `[I]`]. Port the mask as written. The four-corner read (two shape tables, two points each) blends tables by the fractional part of the shape index.
- **AR breakpoint** (`ramp_shaper.h:231-251`) uses exact comparisons `input == 1.0f` and `input == 0.5f`; Bitwig runs Nitro with fast-math, which may break float equality `[I]`. Watch this in the AR comparison.
- Integer state: `wrap_counter_` (counts up to 27 or 81) and extractor durations (sample counts: reset interval is 3 s = 187,500 samples at 62.5 kHz, times 4 for slow clocks) fit `i32` [V by arithmetic].

---

## 3. Control and parameter mapping

All from `tides2/cv_reader.cc:56-133`, `cv_reader_channel.h:48-79` and `tides2/tides.cc:137-237` [V].

Per knob, the hardware computes `value = pot + (cv x cv_scale + cv_offset) x attenuverter_gain`, then clamps. Attenuverter gain is cubic: `a = (att - 0.5)^3 x 8`, so plus or minus 1 at the ends, very fine around centre. In Bitwig this whole CV path is the host's modulation, so we expose the pot value and let Bitwig modulate it. The pot-side conditioning below must be kept.

| Hardware control | Code parameter | Range and conditioning | Notes |
|---|---|---|---|
| Frequency knob | `parameters.frequency` | `CenterDetent(pot) x 96 - 48` semitones, so -48 to +48 (`cv_reader.cc:58-72`). `CenterDetent` (`cv_reader.h:57-67`): dead zone 0.49 to 0.51 snaps to 0.5, rest rescaled by 1.0204 | V/OCT CV adds up to plus or minus 96 semitones; final clamp of frequency plus FM is -128 to +127 (`tides.cc:147`) |
| FM jack and its attenuverter | `parameters.fm` | CV x 96 semitones per full scale x attenuverter. **With no FM cable the attenuverter becomes a plus or minus 1 semitone fine-tune**: `fm = att_lp x 2 - 1` (`cv_reader.cc:94-97`) | In Bitwig: not needed; Frequency is the single pitch control. A fine-tune could go in the Detail panel (optional) |
| Frequency in Hz (free) | | `f = kRoot[range] x 2^(transposition/12)` cycles per sample; `kRoot` = 0.125, 2.0, 130.81 Hz divided by 62,500; times 2 in output modes 2 and 3 (half rate) (`tides.cc:197-200`). Final clamp `min(f, 0.25)` cycles per sample (`poly_slope_generator.h:167`) | Our port normalises by the real sample rate, so the table is `Hz / sample_rate` |
| Shape | `parameters.shape` | pot first goes through a **taper** `Interpolate(kShapeBreakpoints, pot, 8)` with breakpoints 0, .26, .34, .42, .50, .58, .66, .74, 1 (`cv_reader.cc:52-54,108-109`), then CV is added and the sum clamped 0..1 | The ends of the knob travel far; the middle 6/8 covers 0.26 to 0.74. Keep the taper; it is the "front-panel taper" in `docs/modules.md` |
| Slope | `parameters.slope` (pw in code) | 0..1, no taper. In the control range and pw < 0.5 it is skewed: `pw = 0.5 + 0.6 (pw-0.5)/(|pw-0.5| + 0.1)` so a useful range of attack times appears (`poly_slope_generator.h:169-173`) | Shared function: attack/decay ratio (control and AD/AR) or pulse width (audio loop). In `Render`, with an external ramp in AR mode the frequency is multiplied by `1 + 2|pw - 0.5|` (`:175-179`) |
| Smoothness | `parameters.smoothness` | 0..1. Below 0.5: low-pass (`ratio = (2 x sm)^4`, coefficient `f = freq x 0.5 + (1 - freq x 0.5) x ratio`, 2 cascaded one-poles) (`:196-213`). Above 0.5: fold amount `2 (sm - 0.5)`, attenuated by `Tame` at high frequency (`:186-191`) | One knob, two effects, centre 0.5 = neither. At the very left the filter cutoff tracks the cycle frequency (coefficient = freq/2) |
| Shift/Level | `parameters.shift` | `CenterDetent(pot)`, 0..1 (`cv_reader.cc:110-111`), converted inside to plus or minus 1 (`:233-234`). In Frequency mode the 0..1 value picks one of 21 ratio rows (`:240-247`) | Shared function by output mode (section 1). Centre = no shift |
| RANGE, RAMP MODE, OUTPUT MODE switches | `state.range`, `.mode`, `.output_mode` | 3, 3 and 4 positions (above) | Three selectors in the panel |
| Gate/trigger jack | `input[0]` | Edges and high level; rising edge restarts AD/looping; level drives AR | Becomes the **Gate source** (section 4) |
| Clock jack | `input[1]` | see section 4 | Becomes the **Clock source** |
| V/OCT jack | `parameters.frequency` plus CV | `-60 x adc + 25.68` semitones (calibrated) (`settings.cc:63-64`) | Replaced by optional note pitch tracking (section 4) |
| Calibration, colour-blind mode, firmware update, factory test | | | Drop |

**Panel fit (inference).** Controls: three selectors, five knobs, a clock-source and a gate-source selector, four output arrows. Each arrow must be at least 5 x 3 grid units (PANEL017, `docs/modulator-structure.md` section 3), so four arrows take, for example, a 2 x 2 block of 10 x 6 or one row of 3 (15 x 3) plus one. Five knobs and three selectors plus arrows is tight on 17 x 17. Suggestion `[I]`: main 17 x 17 = four arrows, the five knobs and the range/ramp/output selectors; Detail panel (35 x 53 in Key Quantizer, `docs/nitro-notes.md`) = clock source, gate source, Host tempo division base, pitch tracking and fine tune. Knob and selector cell sizes are not known yet and decide this.

**Output labelling.** Each output has a different meaning per output mode; the four arrow labels are fixed names. Whether Bitwig lets a modulator rename an arrow at runtime is unknown `[U]`; use neutral "Out 1" to "Out 4" and describe the meaning in the Detail panel or tooltips.

---

## 4. Outputs and clocking

### Output scaling for Bitwig (recommendation, `[I]`)

A Nitro output of -1 to +1 is bipolar and scaled by the arrow amount (`docs/nitro-notes.md`, tested). So divide the hardware volts: slope outputs by 8 in AD/AR (0 to 1) and by 5 in Looping (-1 to +1); gate outputs (3 and 4 in mode 0) 0 or +1. This keeps every output within plus or minus 1. A negative Level in mode 0 or 1 gives negative values for AD/AR, which the arrow handles.

Four audio outputs from one core are fine on 6.1.10 (`docs/nitro-notes.md`, tested; NITRO014 is over-cautious here). Four arrows in one modulator is the tested two-output pattern scaled up; arrows 1 to 8 tested with an 8-output probe `[U for four arrows in this exact device]`.

### How the hardware clocks (`tides2/tides.cc:180-221`) [V]

- **Nothing patched:** `frequency = kRoot[range] x ratio(transposition)`; ramp not used. AD/AR have no gate so after power-up AD runs one pass then idles at 0; AR sits at 0. Looping free-runs.
- **TRIG patched:** gate flags from the jack; `ramp = NULL`. Edges restart AD/looping, level drives AR.
- **CLOCK patched, TRIG not:** the ramp extractor turns the clock into a 0..1 ramp and a frequency; `ramp` is passed to the generator (`tides.cc:219`), which then follows the ramp instead of free-running. AD envelope: one per clock pulse, lasting the whole period; AR: first half attack, second half release (`ramp_generator.h:135-137`); looping: phase locked.
- **Both patched:** the clock sets the envelope speed (frequency), the trigger fires it (`ramp = NULL` because TRIG is patched).
- **Frequency knob when clocked:** it chooses one of 20 ratios, 1/16 to 16 (`kRatios`, `tides.cc:108-129`) through `ratio_index_quantizer` (20 steps, hysteresis 0.05) fed with `0.5 + transposition x 0.0105`, i.e. the pot plus V/OCT plus FM in semitones divided by 95 (`tides.cc:186-187`). Entries 9 and 10 are both 1:1 (a dead zone in the middle) [V].
- **Clock in the audio range** uses the "smooth" tracking (PLL-style) version of the extractor and, in AR, forces an integer period (`tides.cc:188-193`). In Low and Medium it uses the pattern-predicting version [V].

### Mapping to Free, Host tempo, Notes (CLAUDE.md scheme) [I]

The hardware has two inputs, so there are two choices to expose, not one: a **gate/trigger** (what starts and ends the envelope) and a **clock** (what sets the speed).

| Clock source | Replaces | Ramp / frequency | Notes |
|---|---|---|---|
| **Free** | CLOCK unpatched | `frequency = kRoot[range] x 2^(t/12)` | Direct port |
| **Host tempo** | CLOCK from a steady pulse | No ramp extractor. A pulse is a fixed unit of the beat position (for example one beat); the ramp is `frac(beat_time x ratio)` with the 20 clock ratios of `kRatios` chosen by Frequency, and the frequency is `beats_per_frame x ratio / pulse_in_beats`. Needs f64 beat time (yes: `beat_time` is `audio f64`) | Locked to the project even through loops and jumps, as CLAUDE.md asks. The hardware's `wrap_counter` and `q` machinery exists to follow a measured clock and becomes `frac(T x ratio)` here |
| **Notes** | CLOCK from the note rhythm | Each note-on is a rising edge into the ported `RampExtractor` (section 5), with the note length as the pulse's on-time | The extractor predicts the next edge from the history of 16 pulses, tries nine strategies, and also uses the gate width if it is steady (`ramp_extractor.cc:102-124,264-273`) |

| Gate source | Replaces | Notes |
|---|---|---|
| **Off** | TRIG unpatched | AD/AR are idle in Free and run per clock pulse in Host/Notes. Looping runs |
| **Notes** | TRIG from played notes | Note-on is the rising edge, note-off the falling edge. AD: fires on each note-on. AR: attack while a note is held, release on note-off, the natural case. Looping: restarts the cycle on note-on (key sync) |

Pitch tracking (`modules.md`: optional) is a transposition added to `t`: `(key - reference)` semitones. The hardware's 0 V reference is the kRoot pitch, 130.81 Hz, MIDI note 48 `[V for the frequency, I for the note number]`.

**Hardware-matching consequence:** with Gate = Notes and Clock = Host or Notes, the hardware "both patched" semantics apply: the clock only sets speed and notes fire the envelope. With Clock = Host or Notes and Gate = Off, the hardware "clock only" semantics apply: the ramp drives everything.

**Edge cases to decide (open questions, section 8):** play state stopped (Host tempo), chords and overlapping notes (one pulse or one per note), polyphony (mono is the sane first target), and what AD and AR do in Free with Gate off (the hardware does nothing).

---

## 5. Quirks and traps

Each `[V]` with file and line.

1. **Three ratio rows look wrong.** `control_ratio_table_` row 7 is `{0.75, 3}` (every other 0.75 has q = 4), row 13 `{2.0, 2}`, row 14 `{1.5, 3}` and `{2.0, 2}` (`poly_slope_generator.cc:69,77,78`). `q` is the number of master cycles after which the pattern repeats; it should equal the ratio's denominator. These may be upstream typos or intentional. **Copy verbatim for the reference check; do not fix without Andy.** Whether it is audible is untested.
2. **Output mode is the only thing that resets the filter** (`tides.cc:204-207`). Ramp-mode and range changes do not reset anything, and `TestModeChangeCrash` (`test/tides_test.cc:183-219`) exists because mode changes once crashed. In Nitro no crash is possible, but switching modes may click; allow it.
3. **`set_next_ratio` is called only in Frequency mode** (`poly_slope_generator.h:240-247`); in the other modes the stale row is still read, but only index 0, and index 0 is `{1.0, 1}` in every row, so it is harmless `[I]`.
4. **Half-rate modes feed the extractor 4 samples** while it was initialised for 62.5 kHz (`tides.cc:165-169`, `ramp_extractor.cc:70`); only its idle timeout (`reset_interval_`) is affected `[I]`.
5. **Latency compensation in the extractor** uses `block_size` (`ramp_extractor.cc:177-178`: `2 x block_size / period x f_ratio`). A per-sample port must define an equivalent constant (16 samples at 62.5 kHz = 2 blocks) `[I]`.
6. **Gate edge reconstruction.** The two gate inputs are read at 31.25 kHz and the missing samples are filled (`tides.cc:173-178`); irrelevant for us, our gate edges are exact.
7. **Aliasing control.** `Tame(f0, harmonics, order)` (`poly_slope_generator.h:396-402`) cuts Shape and fold amounts as frequency approaches Nyquist. At Low and Medium it equals 1 (frequency less than about 5e-4 of the sample rate); it matters only in the audio range. Copy it as is.
8. **Smoothness filter coefficient** reads `ramp_generator_.frequency(source)` (`:205`), the current phase increment, not the pot, so the filter follows speed and clock changes.
9. **AD at start-up.** Phase starts at 0 and advances with no trigger, so one envelope plays when the module loads (`ramp_generator.h:112-123`). Decide whether to copy (it costs nothing) or start idle.
10. **Division and `fabsf` everywhere:** `0.5/(1e-6 + pw)` in AR (`ramp_generator.h:147`), `1/pw`, `1/(1-pw)`, `d/frequency` in the band-limited code, `1/period` in the extractor. A zero divisor is guarded by the `CONSTRAIN(pw, 2|f|, 1-2|f|)` calls only on the paths that use them (`ramp_shaper.h:141,192`). A port must keep the guards `[I]`.
11. **Table read past the end.** `Shape()` reads `[idx+1]` and `[idx+1025+1]`: that is why each table has 1025 entries and the tables are laid out at stride 1025 (`ramp_shaper.h:223-226`, `poly_slope_generator.h:285`). The `shape_table` offset for phasor mode is `shape x 5.9999 + 5`, so tables 5 to 11; for audio looping `shape x 3.9999`, so tables 0 to 4 (`:235-236`) [V].
12. **Folding tables** are indexed past 1.0 slightly (`+4` guard entries, 1028) (`lookup_tables.py:117-132`) [V].
13. **Hardware effects we do not model:** DAC quantisation to 14 bits, 31.25 kHz hold, ADC noise, cubic attenuverter law. Not needed.
14. **Header typo:** `poly_slope_generator.h` and `ramp_shaper.h` have "to enable, copy" instead of "to use, copy" in the licence text (line 8). Use the correct MIT text (as in the other files) in credits.

### What is hard in Nitro (all `[I]` or `[U]`)

| Issue | Detail | Mitigation |
|---|---|---|
| Table size | About 14,900 numbers (12,300 `int16`, 2 x 1028 and 2 x 257 floats) | `[U]` Probe a core with a constant or state array of this size and its initialisation cost. If large tables are a problem, the control tables are smooth: 257 points per table with linear interpolation may be enough, but then the port is no longer bit-exact against the reference |
| Computing tables at start-up | Needs `sin`, `cos`, `atan`, `acos`, `tan`, `exp`, `log` (only in `lookup_tables.py`) | Embed the numbers; never compute at run time. No trig in the DSP loop |
| Process rate | Nitro modulators may not run per-sample at the host rate `[U]` | Probe this first. The audio range needs a per-sample rate of at least about 5 x the highest frequency |
| Variants | 3 x 4 x 2 x (ramp or no ramp) templates | One function with branches |
| Integers | Nitro has `i32` (no `u32`) | Counters and durations fit in `i32` |
| Truncation | `static_cast<int32_t>(x)` rounds toward zero; Nitro's float-to-int may floor `[U]` | Inputs are all non-negative in the DSP paths read here, so equal either way; check in a probe |
| Fast-math | Exact `== 1.0f` and `== 0.5f` in the AR waveshaper; denormals in the one-pole filters | Test AR against the reference; add a small offset only if it fails |
| Division | Many divisions per sample, no trig | Fine on a modern core; measure CPU `[U]` |
| State size | Whole engine is under 150 floats plus 16 pulse records (3 values each) plus the extractor's 18 floats | Small |
| Blocks vs samples | Upstream is 8 or 4 samples per call with per-block interpolated parameters; Nitro processes per sample | Section 2 |

---

## 6. Existing ports and references

| What | Licence | Use |
|---|---|---|
| **Upstream** `pichenettes/eurorack`, `tides2/` and `stmlib/` | **MIT** (file headers "Copyright 2017 Emilie Gillet", read in `tides2/*.cc`; repo README: "Code (STM32F projects): MIT", "Hardware: cc-by-sa-3.0") [V] | MIT is compatible with our AGPLv3. Keep the copyright and permission notice in the repo (credits file) and in each ported source. Hardware files (schematic, PCB, panel art) are CC-BY-SA-3.0: do not copy panel artwork (CLAUDE.md) |
| **VCV Rack Audible Instruments** `src/Tides2.cpp` (https://github.com/VCVRack/AudibleInstruments) | Source `src/`: GPL-3.0-or-later, (c) Andrew Belt and contributors. Panel graphics (c) Emilie Gillet, used with permission only. `gh api` licence field reads NOASSERTION because `LICENSE.md` is custom [V, read `LICENSE.md` 2026-12-18] | Read-only reference: how the upstream engine is wrapped (block size, 1.7 V gate threshold, 12 semitones per volt for FM, extractor max frequency 40 Hz). It adds nothing that the MIT engine does not give. **Do not copy**; if code were ever taken the GPL terms would also apply to it (compatible with AGPLv3 only through its "or later" clause and the AGPL 13 combination rule, not worth it). Last push 2023-09-14 |
| **Macro 24** (Plaits in Nitro) | GPL-3.0 (repo licence). DSP part is a port of MIT code, with notices in its `THIRD_PARTY.md` [V, https://github.com/mindbpsytrance-ctrl/macro-24] | The model for "port, then prove": it has a native reference renderer and Python comparison scripts (`source/plaits/compare_voice.py`, `check_all.py`, `compare_engine.py`) that compare the Nitro DSP's output with the original C++ sample by sample, bit-exact without fast-math. Its README warns of fast-math drift of -30 to -50 dB on chaotic patches. GPL-3.0 only: the licence is not a problem for AGPLv3 if we copied code, but we should write our own harness. Linux 6.1.7 only |
| **Tides v2 alternate firmware** ("Tides Digital Atavism", https://lazerfalcon.itch.io/tides-v2-alternate-firmware) | Not read; licence unknown | Hardware firmware, not relevant; **do not use** |
| **Another Bitwig/Nitro port of Tides 2** | | **None found** (standard searches 2026-12-18: web, GitHub repo search "tides2", "bitwig nitro tides"; the hits were VCV Rack and unrelated repos) |

---

## 7. Test plan

Constraint: this brief does not build anything. The plan is for the port session.

**Reference harness (native).** The upstream `tides2/test/tides_test.cc` already renders every ramp mode x output mode and the ramp extractor to WAV (24 combinations plus the PLL and slow-clock tests, `tides_test.cc:108-181,221-335`). Its makefile is macOS-specific (`-Wl,-no_pie -lprofiler`) and its block size is 6, which is not the hardware's 8, so write our own small driver (outside `third_party/`, GPL-neutral: it only links MIT code) that:
1. includes `tides2/poly_slope_generator.cc`, `ramp_extractor.cc`, `resources.cc` and `stmlib/dsp/units.cc`, compiled natively (a MinGW-w64 or MSYS2 `g++` is enough; no SSE-only code in the DSP, the test only sets flush-to-zero);
2. calls `PolySlopeGenerator::Render` with block 8 (or 4 for modes 2 and 3) and fixed parameter blocks, writes **float** per-sample output for the four channels (not DAC codes), and the extractor's ramp and frequency for pulse patterns;
3. uses the fixtures' `PulseGenerator` test patterns (`test/fixtures.h:49-56`) for gates and clocks.

**Comparison grid.** Ramp mode (3) x output mode (4) x range (Low/Medium vs High: 2) = 24, each with: (a) default knobs; (b) a sweep of each of Shape, Slope, Smoothness (below and above centre) and Shift one at a time; (c) free-run, gate-driven and external-ramp sources. 2 to 10 s of audio each at the reference rate of 62.5 kHz.

**Tolerance.**
- Without fast-math (offline Nitro or its equivalent): demand bit-exact or at most -120 dB, as Macro 24 reports for its port.
- With the Bitwig fast-math build: no feedback loops in this engine, so expect small drift only. Suggest -80 dB or better for deterministic paths (AD, AR, looping, all output modes), and compare timing of gate edges to within one sample.
- Ramp extractor (Notes clock): decisions are discrete (best of nine predictors, `prediction_error_` compares). Compare the **period it locks to** and the time to lock (within 5 percent), not each sample, for the test patterns in `tides_test.cc:280-335`.

**Offline run of our Nitro code.** The blueprint can compile and (per Macro 24) the original author renders Nitro offline from `.nitro.in` templates with `build_nitro.py`; the method for running Nitro offline outside Bitwig has **not been read** by me `[U]`. Find out how Macro 24 renders its Nitro reference before promising sample-exact tests. A fallback is a Python transliteration of the Nitro code compared with the C++, as a stepping stone.

**In Bitwig (Andy).**
1. Each of the 12 ramp x output mode combinations at Low and Medium: map each output arrow to a visible parameter; check polarity (AD/AR 0..1, looping plus or minus 1), gates at 1, the Amplitude pointer crossfade, Slope/Phase offsets, and Frequency ratios.
2. Host tempo: set a project tempo; look for one cycle per beat (ratio 1), lock after loop and jump, tempo ramp, and stopped transport.
3. Notes: AR holds while a key is down; AD fires per note; the extractor locks after about 4 notes of a steady rhythm.
4. Cold recall (Polarity's known trap): save, quit Bitwig, reopen; check that range, ramp mode, output mode and clock source come back, and the four arrows' mappings.
5. Listening: High range at several pitches for aliasing with Shape and Smoothness extremes; Slope as pulse width.

---

## 8. Open questions

**For Andy (product)**
1. **Output scaling:** one unit = 8 V for AD/AR and 5 V for Looping (so the hardware shape is preserved), or one scale for everything? Recommendation: as in section 4.
2. **Version 1 scope:** all three ranges, or Low and Medium only first, with High (audio) after the process-rate probe shows what the modulator can do? Recommendation: Low and Medium first. A modulator is a control source; the audio range adds anti-aliasing work and most of the risk.
3. **Gate behaviour in Free with no gate** (the hardware AD/AR then do nothing): idle until a note, or retrigger on a timer? Recommendation: idle until a note (matches hardware), with Gate = Notes as the default.
4. **Host tempo unit:** one pulse per beat (quarter note) with ratios 1/16 to 16, or a user-selectable base (bar, beat, 1/16)? Recommendation: selectable, default beat.
5. **Polyphony:** mono first (any held note), per-voice later? Recommendation: mono.
6. **Panel:** main panel with four arrows and the five knobs, clock and gate selectors in a Detail panel?
7. **Quirks:** keep the three suspect ratio rows exactly as upstream (recommendation) or correct them?
8. **Names:** device display name and ID (no upstream names) - Andy's call before anything is published.

**For a Bitwig test (needs probes, in this order)**
1. **Modulator process rate:** is the core called per sample at the host rate? (sets whether the audio range is possible).
2. **Large constant tables or state arrays** (about 15,000 values) in a Nitro core: do they build, load, and at what cost?
3. **Note event timing** inside a block, and chords/overlap: do two note-ons arrive as two events with their own sample positions?
4. **`beats_per_frame` and `beat_time` when stopped, on loop and on jump.**
5. **Float-to-int conversion and exact `==` under fast-math** (AR breakpoint).
6. **Four mapped arrows** in the real device and **recall** of all four after a cold restart (the 4/5/6/8-output probes did not check recall).
7. **Can an arrow label change at runtime** (Out 1 to 4 meaning per output mode)?
8. **How Macro 24 runs its Nitro DSP offline** for sample comparison (read its `source/plaits/build_nitro.py` and `compare_voice.py`; licence GPL-3.0, so learn from it, write our own).
