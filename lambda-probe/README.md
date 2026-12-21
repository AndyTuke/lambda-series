# Probes

Small test devices, each answering one question about what Bitwig allows. A probe stays here only while its result is pending. Once the result is recorded in `docs/nitro-notes.md`, its folder is deleted (git history keeps it: the earlier probes, from the output-count, table-size, process-rate, host-input and panel tests, were removed in the commit that created `lambda-core`).

Every probe is built from `lambda-core` (see its README). Build: run the workspace's `build.py`. Gate: `scripts/modulator_preflight.py <workspace> --compiler-inputs <compiler-inputs.json>` from the Blueprint clone. Test copies go in `D:\Dev\test-devices\windows-6.1.10`.

| Probe | Question |
|---|---|
| `ebb-check` | Does λ Ebb's Nitro DSP match the C++ port inside Bitwig? Expected values: `lambda-tides2/port/build_expected.cmd`. |
