# Modulator probe (backlog #22)

Two tiny modulators that answer one question: **can a Nitro modulator have several outputs, each with its own mapping arrow?** Built with `lambda-common/modulator_build.py` (document shell from Polarity's `devices/common/modulator.py`, used with his permission) and the Device Blueprints toolchain (`tools/nitro/README.md`).

| Device | Outputs | Values |
|---|---|---|
| Probe One Out (`one/`) | 1 | 0.5, plus the Offset knob |
| Probe Two Out (`two/`) | 2 | 0.25 and 0.75, plus the Offset knob |

Both have an **Offset** knob (-100% to +100%) that moves every output by up to 25%, which also proves the outputs are live and gives the Nitro core a connected input (the live compiler recurses on inputless constant cores).

**Build and check** (from the blueprint clone, environment as in `tools/nitro/README.md`): `python scripts/modulator_preflight.py D:\Dev\lambda-series\lambda-probe\one --compiler-inputs <compiler-inputs.json>`, same for `two`, then run each workspace's `build.py`. Both passed offline on 2026-12-18 (semantic probe skipped for 6.1.10). The artifacts' SHA-256: One `f41e5508...3882`, Two `f2f9c3ed...9f1f` (bipolar rebuild: Out1 = Offset, Out2 = −Offset, both −1 to +1).

## Test in Bitwig 6.1.10 (through Patchbay)

The artifacts are in `D:\Dev\test-devices\windows-6.1.10` (already a Patchbay device folder). Start Bitwig from Patchbay, then:

1. **Probe One Out.** Add it as a modulator on a device (browser, Modulators). Does it show one arrow plus the Offset knob? Map the arrow to a parameter. Does that parameter sit at about 50%? Move Offset: does it move?
2. **Probe Two Out.** Does it show **two** arrows (Out1, Out2) plus Offset? Map Out1 to one parameter and Out2 to another. Do they sit at about 25% and 75% and both follow Offset?
3. **Recall.** Save the project, close Bitwig completely, reopen it through Patchbay. Do both mappings come back to the right parameters, not swapped or lost?
4. Report anything odd: arrows missing or overlapping, both arrows driving the same value, a mapping that disappears after reopening, an error toast.

## Host probes (#23): transport and notes

Two more modulators, three outputs each (the gate blocks four or more audio outputs in one core on Windows 6.1: NITRO014). Map each arrow to a parameter that starts at its minimum, so the movement shows.

**Probe Transport** (SHA-256 `abab3d21...20ba`) reads the host transport through the same transport component the Step Sequencer uses (outports 0, 1, 2):
- **Play**: 0, and 1 while the transport plays.
- **Bar**: a 0 to 1 ramp across a 4 beat bar. At 120 bpm that is one ramp every 2 seconds.
- **Tempo**: bpm / 256, so 120 bpm gives about 0.47. Change the project tempo and watch it follow.

**Probe Notes** (SHA-256 `9a39fb64...2adff`) reads the notes sent to the modulator's track:
- **Held**: notes held / 8.
- **Key**: last key / 127 (middle C, key 60, gives about 0.47).
- **Vel**: last velocity, clamped to 1. If soft and hard notes give different values, velocity is 0 to 1; if every note gives 1, it is on a 0 to 127 scale.

Report: does each device load, does each output move as described, and does anything stay at 0?

## Output-count ladder (#24): Probe Out 4, 5, 6 and 8

One core with 4, 5, 6 or 8 audio outputs, to find out whether Blueprint's four-output rule (NITRO014) is real on Windows 6.1.10. The gate only warns for modulators, so these build and pass. They read the host beat position, so **start the transport**: output k is a 0 to 1 ramp that repeats k times per 4 beat bar. Arrows are in reading order, three across, with no name fields.

SHA-256: Out 4 `6d01b025...5d68`, Out 5 `43c29cff...a2ca`, Out 6 `d2e0aca7...4734`, Out 8 `554c1533...db05a`.

Load them one at a time, lowest first, and note what happens: does Bitwig crash, refuse to load, load with dead arrows, or work with every arrow driving its own parameter?

## Table-size probe (#19): Probe Table 4k, 16k and 64k

Can a Nitro core hold the constant tables a port needs? Tides 2 carries about 14,900 table values. The compiler takes 64,000 in about a second; these probes ask whether **Bitwig loads** a modulator that size. Each core holds two tables, a float ramp and an integer table (the 4k build has 2 x 2,000 values, the 16k build 2 x 8,000, the 64k build 2 x 32,000). `gen_table_probe.py` writes `probe.nitro` for any size.

- **Ramp:** bipolar, -1 to +1, so it follows the Offset knob (-100% to +100%) one to one. Map this arrow at 100% to a parameter and turn Offset from its minimum to its maximum: the parameter should move smoothly from below its base to above it, and sit at its base with Offset centred. A flat or stuck output means the table did not arrive.
- **Hash:** the core hashes the integer table, 128 entries per frame, then shows 1 if the hash matches the value computed at build time, or 0.25 if it does not. It reads 0 while still working.
- **Done:** how far through the hash the core is, 0 to 1.

Test each build twice: load it fresh, then **save, close Bitwig fully, reopen** and look at Hash again. The gate warns (NITRO007) that state arrays may not be initialised in a predictable order when a project is recalled, and a failed hash after reopening would show that.

SHA-256 (bipolar Ramp): 4k `c678dfaf...e151`, 16k `ac6abab8...b237`, 64k `5acba6da...da0a`.

## Process-rate probe: Probe Rate

How often does a modulator's `process` run? Each call, the probe works out how many audio frames passed since the last call (beat position moved, divided by beats per frame). **Play the transport.** Do not read the arrow colours: read numbers. Set a parameter with a numeric readout and a base of 0 (Tool's Width, 0 to 200%), map one arrow to it at 100%, and read the value: it is 200% x the output.

- **Alive:** 0 until the beat position has been seen moving, then 1 (Width reads 200%). If it stays 0, the transport is not reaching the core and the other two mean nothing.
- **F16:** frames per call / 16, clamped. One frame per call reads 6.25% of full (Width 12.5%), 8 frames read half.
- **F1024:** frames per call / 1024, clamped. 512 frames per call read half (Width 100%), 1024 or more read full.

Reading: F16 at 6% and F1024 near 0 means `process` runs every audio frame. F16 full and F1024 part-way means it runs once per block; frames per call = F1024 x 1024.
