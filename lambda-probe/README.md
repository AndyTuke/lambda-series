# Probes

Small test devices, each answering one question about what Bitwig allows. A probe stays here only while its result is pending. Once the result is recorded in `docs/nitro-notes.md`, its folder is deleted (git history keeps it: the earlier probes, from the output-count, table-size, process-rate, host-input and panel tests, were removed in the commit that created `lambda-core`).

Every probe is built from `lambda-core` (see its README). Build: run the workspace's `build.py`. Gate: `scripts/modulator_preflight.py <workspace> --compiler-inputs <compiler-inputs.json>` from the Blueprint clone. Test copies go in `D:\Dev\test-devices\windows-6.1.10`.

| Probe | Question |
|---|---|
| `led-click` | Does one click on an LED button step the setting, and does a click on an SVG LED reach the popup under it? |
| `cycle-read` | Click-to-cycle (Polarity's trigger pattern) where the writer core reads the setting: does a graph loop load and work? |
| `cycle-count` | The same, the writer keeping its own count: does it drift from the knob? |
| `led-two` | (Answered; kept because led-two-count builds from it.) Two LED buttons (Ramp, Output), each with its own writer core, wired as in λ Ebb rev 9: do both step, independently? Andy, 2026-12-20: Ramp (first) steps, Output (second) does not. |
| `led-two-count` | LED Two with writers that keep their own count (no read-back loop, as Polarity's dice): do both step? Yes (Andy, 2026-12-20). Still open: does the count stay right after save and reopen? |
| `ebb-check` | Does λ Ebb's Nitro DSP match the C++ port inside Bitwig? Expected values: `lambda-tides2/port/build_expected.cmd`. |
