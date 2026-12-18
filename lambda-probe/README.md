# Modulator probe (backlog #22)

Two tiny modulators that answer one question: **can a Nitro modulator have several outputs, each with its own mapping arrow?** Built with `lambda-common/modulator_build.py` (document shell from Polarity's `devices/common/modulator.py`, used with his permission) and the Device Blueprints toolchain (`tools/nitro/README.md`).

| Device | Outputs | Values |
|---|---|---|
| Probe One Out (`one/`) | 1 | 0.5, plus the Offset knob |
| Probe Two Out (`two/`) | 2 | 0.25 and 0.75, plus the Offset knob |

Both have an **Offset** knob (-100% to +100%) that moves every output by up to 25%, which also proves the outputs are live and gives the Nitro core a connected input (the live compiler recurses on inputless constant cores).

**Build and check** (from the blueprint clone, environment as in `tools/nitro/README.md`): `python scripts/modulator_preflight.py D:\Dev\lambda-series\lambda-probe\one --compiler-inputs <compiler-inputs.json>`, same for `two`, then run each workspace's `build.py`. Both passed offline on 2026-12-18 (semantic probe skipped for 6.1.10). The artifacts' SHA-256: One `0d950dbb...1eeb`, Two `57bde30f...50e7` (full-range rebuild: Out1 = 0.5 + 0.5 × Offset, Out2 = 0.5 − 0.5 × Offset).

## Test in Bitwig 6.1.10 (through Patchbay)

The artifacts are in `D:\Dev\test-devices\windows-6.1.10` (already a Patchbay device folder). Start Bitwig from Patchbay, then:

1. **Probe One Out.** Add it as a modulator on a device (browser, Modulators). Does it show one arrow plus the Offset knob? Map the arrow to a parameter. Does that parameter sit at about 50%? Move Offset: does it move?
2. **Probe Two Out.** Does it show **two** arrows (Out1, Out2) plus Offset? Map Out1 to one parameter and Out2 to another. Do they sit at about 25% and 75% and both follow Offset?
3. **Recall.** Save the project, close Bitwig completely, reopen it through Patchbay. Do both mappings come back to the right parameters, not swapped or lost?
4. Report anything odd: arrows missing or overlapping, both arrows driving the same value, a mapping that disappears after reopening, an error toast.
