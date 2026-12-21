# Releasing a device

A release is one zip per device on the repo's GitHub Releases page, made by `tools/release.py`. The script only builds the zip; uploading is done by hand, and only when Andy says so.

## Steps

1. Commit everything. The script refuses uncommitted work, except for a `--allow-dirty` trial, whose README is marked TRIAL.
2. `python tools/release.py ebb 0.1.0`. This runs the layout check, the Blueprint gate and the build, then writes `local/release/lambda-ebb-0.1.0-windows-bitwig-6.1.10.zip`. The zip holds the device, README.txt (made from `tools/release/README.txt.in`), LICENSE.txt and THIRD_PARTY_LICENSES.md.
3. Copy the `.bwmodulator` from the zip's folder into the test folder and run the tests below in Bitwig, on that exact file.
4. Make a GitHub release tagged `ebb-v0.1.0`, attach the zip, and write the release notes.

## Before the first release of a device

- The repo is public, so the source is available as AGPLv3 requires.
- The device's UUID (in its `bitwig-project.json`) is final. Changing it after release breaks saved projects.
- Its parameter identifiers are final, for the same reason.

## Tests on the release file (λ Ebb)

- Probe Ebb Check (`lambda-probe/ebb-check`) is green: the Nitro DSP matches the C++ port inside Bitwig.
- All 12 Ramp x Output combinations modulate, and the curve and the four light bars follow.
- Range green: Frequency steps through the note values, the readout at the bottom right follows, and with Gate on Sync the cycle stays in time with the song while it plays. Range amber: free speed, and the readout is blank.
- Gate on Notes: each note restarts the slope.
- Output green (Amplitude): Shift sweeps the modulation from Out1 to Out4.
- Save, close Bitwig fully and reopen: the settings, LEDs, curve and mappings all come back.
