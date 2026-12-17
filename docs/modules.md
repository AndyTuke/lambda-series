# Module roadmap

Every module in the upstream eurorack repository, with its type, where its code or design comes from and the plan.
Each module that is built has a product folder `lambda-<module>` (module code, smoke test, plugin entry and README). Modules not built yet have a README placeholder under `planned/`. New products start from [tools/adapter_template](../tools/adapter_template/README.md) with `tools/new_adapter.py`.

**Order (Andy, 2026-12-17):** Plaits, then Tides, then the other modulators (Stages, Marbles, Peaks, Streams, Frames), then the rest.

## Where the code or design comes from

| Origin | What it is | Licence (upstream) | Notes |
|---|---|---|---|
| digital-MIT | Digital module, STM32 firmware | MIT | Used as-is from the pinned submodule, with an adapter. |
| digital-GPL3 | Digital module, AVR firmware (Branches, Grids, Edges) | GPLv3 | Compatible with AGPLv3 (the licence this project uses with JUCE). Needs porting off `avrlib`. Not started. |
| analogue | No firmware. Eagle schematic and board files in `hardware_design/pcb` | CC-BY-SA-3.0 | A DSP circuit model written from the schematic. See the analogue note below. |

## Modules

### Done

| Upstream | What it is | Type | Origin | Notes |
|---|---|---|---|---|
| [`plaits`](../lambda-plaits/README.md) | Macro oscillator | oscillator | digital-MIT | Plugin: Macro Oscillator (working title). |
| [`tides2`](../lambda-tides2/README.md) | Tidal modulator (2018): 4-channel poly LFO, envelope and oscillator | modulator | digital-MIT | Plugin: Poly Slope Generator (working title). To do: tempo sync / external clock. |
| [`stages`](../lambda-stages/README.md) | Segment generator: envelopes, LFOs, portamento, sample and hold, chained segments, 6 channels | modulator | digital-MIT | Plugin: Segment Generator (working title). Gate source per channel: none (chains onto the group before), note gate, or host clock. Sequencer mode comes from the upstream grouping rules. To do: more gate options (note retrigger), pitch tracking for Alt. |
| [`marbles`](../lambda-marbles/README.md) | Random sampler: random gates (T) and voltages (X, Y) with controllable distribution | modulator | digital-MIT | Plugin: Random Sampler (working title). Clocks: free, host tempo, MIDI note-ons. |

### Next (modulators)

| Upstream | What it is | Type | Origin | Notes |
|---|---|---|---|---|
| [`peaks`](../planned/peaks/README.md) | Dual trigger converter: envelopes, LFOs, drum sounds, pulse tools | modulator | digital-MIT | Multi-function; each function can be a mode. |
| [`streams`](../planned/streams/README.md) | Dual dynamics gate: envelope follower, vactrol-style gate, compressor, filter | modulator/effect | digital-MIT | Needs audio inputs in the rate/block adapter (backlog). |
| [`frames`](../planned/frames/README.md) | Keyframer and mixer: 4-channel modulation mixer driven by a frame position | modulator | digital-MIT | Mostly control logic; good fit for host modulation. |

### Later

| Upstream | What it is | Type | Origin | Notes |
|---|---|---|---|---|
| [`tides`](../planned/tides/README.md) | Tidal modulator (original 2013): 2 outputs, ramp/LFO | modulator | digital-MIT | Older sibling of tides2; may fold in as a mode of the Poly Slope Generator. |
| [`braids`](../planned/braids/README.md) | Macro oscillator (original, 2013) | oscillator | digital-MIT | Superseded by Plaits; still distinct sound. |
| [`rings`](../planned/rings/README.md) | Resonator: modal, sympathetic strings, modulated string models | instrument/effect | digital-MIT | Audio input and strum triggers. |
| [`elements`](../planned/elements/README.md) | Modal synthesiser: bow, blow and strike exciters into a resonator | instrument | digital-MIT | Large; many parameters. |
| [`clouds`](../planned/clouds/README.md) | Texture synthesiser: granular processor | effect | digital-MIT | Needs audio inputs; large buffer memory. |
| [`beads`](../planned/beads/README.md) | Texture synthesiser (successor to Clouds) | effect | digital-MIT | Upstream notes the code is provided as is and unverified on hardware. |
| [`warps`](../planned/warps/README.md) | Meta-modulator: cross-modulation, vocoder, wavefolder | effect | digital-MIT | Needs two audio inputs (carrier and modulator). |
| [`yarns`](../planned/yarns/README.md) | MIDI to CV interface: voices, arpeggiator, clock | MIDI utility | digital-MIT | Hardware-specific; useful parts are the note allocation and arp. |

### Needs porting

| Upstream | What it is | Type | Origin | Notes |
|---|---|---|---|---|
| [`branches`](../planned/branches/README.md) | Dual Bernoulli gate: probabilistic gate routing | utility | digital-GPL3 | AVR code under GPLv3. Allowed under AGPLv3, but needs porting from avrlib. |
| [`grids`](../planned/grids/README.md) | Topographic drum sequencer | sequencer | digital-GPL3 | AVR code under GPLv3. Allowed under AGPLv3, but needs porting from avrlib. |
| [`edges`](../planned/edges/README.md) | Quad chiptune digital oscillator | oscillator | digital-GPL3 | AVR code under GPLv3. Allowed under AGPLv3, but needs porting from avrlib. |

### Idea (circuit model)

| Upstream | What it is | Type | Origin | Notes |
|---|---|---|---|---|
| [`ripples`](../planned/ripples/README.md) | Liquid 2-pole band-pass, 2-pole low-pass and 4-pole low-pass filter | filter | analogue | Circuit model from the schematic. OTA ladder; the most involved analogue model. |
| [`blades`](../planned/blades/README.md) | Dual multimode filter | filter | analogue | Circuit model from the schematic. |
| [`shelves`](../planned/shelves/README.md) | EQ filter (shelving) | filter | analogue | Circuit model from the schematic. |
| [`veils`](../planned/veils/README.md) | Quad VCA | utility | analogue | Simple model: gain with response curve and saturation. |
| [`blinds`](../planned/blinds/README.md) | Quad VC-polariser | utility | analogue | Simple model: bipolar gain stage. |
| [`shades`](../planned/shades/README.md) | Triple attenuverter | utility | analogue | Trivial model; useful as modulation scaling. |
| [`kinks`](../planned/kinks/README.md) | Rectifier, analogue logic, sample and hold, noise | utility | analogue | Several small models in one. |
| [`links`](../planned/links/README.md) | Buffer and mixer | utility | analogue | Trivial model. |

### Skipped

| Upstream | What it is | Type | Origin | Notes |
|---|---|---|---|---|
| [`ears`](../planned/ears/README.md) | Contact microphone | hardware | analogue | A hardware transducer: nothing to model in a plugin. |
| [`volts`](../planned/volts/README.md) | +5V power module | hardware | analogue | Power supply: nothing to model. |

## Analogue modules: circuit models

Every analogue module ships its Eagle schematic (`.sch`) and board (`.brd`) in `third_party/eurorack/<module>/hardware_design/pcb`, plus a bill of materials (`.xlsx`). So the circuits can be studied and modelled: read the schematic, derive the signal path and component values, and write the DSP as a circuit model (for example a zero-delay-feedback filter with the OTA non-linearity for the filters).

- **Easy:** Shades, Links, Blinds, Veils, Kinks. These are gain stages, mixers, rectifiers, a sample-and-hold and a noise source, so a faithful model is small.
- **Harder:** Ripples, Blades, Shelves. The filters need the non-linear OTA behaviour modelled from the schematic's component values, and tuned by ear against known hardware behaviour.
- **Licence question (open, see the backlog):** the hardware files are CC-BY-SA-3.0 (attribution and share-alike). A DSP model is our own expression rather than a copy of the files, but it is derived from the design, so it should credit the source and be shared under compatible terms. CC-BY-SA-3.0 is not formally one-way compatible with GPL-family licences (4.0 is). This is not legal advice; it should be checked before any analogue model is released.

## Product names

Product names are original working titles, never the upstream module name or Mutable Instruments (see CLAUDE.md). Folder and file names may name the original, and credits do.
