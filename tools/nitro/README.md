# Nitro toolchain (Windows x64, Bitwig 6.1.10)

How the build setup on Andy's PC was made and used. Nothing here is Bitwig's code or a key; the Bitwig JARs are read from the installed Bitwig at build time only.

**Layout (all on D:, nothing on C:)**

| What | Where |
|---|---|
| Device Blueprints clone (commit `bdc5341`) | `D:\Dev\bitwig-devices-blueprint` |
| JDK 21 (Temurin ZIP, no installer) | `D:\Dev\tools\jdk-21.0.13.1+2` |
| Rust (rustup, `--no-modify-path`) | `D:\Dev\tools\rustup` and `D:\Dev\tools\cargo` |
| Python 3.12 venv | `D:\Dev\bitwig-devices-blueprint\.venv` |
| Pip cache and temp | `D:\Dev\tmp` |
| Built test devices Patchbay scans | `D:\Dev\test-devices\windows-6.1.10` |

**Bitwig 6.1.10 profile.** Upstream has no 6.1.10 profile. `blueprint-windows-6.1.10.patch` adds one to `scripts/compiler_profiles.py` (the 6.1.10 `bitwig.jar` hash `7095e738…fa4cb3`; `libs.jar` is the same as 6.1.7's) and a project overlay for the demo. Apply it in the clone with `git apply`. The semantic probe only exists for 6.1.3 and 6.1.7, so preflight reports `NITRO026` (skipped) for 6.1.10: a known gap, not a failure.

**Environment for every command** (PowerShell):

```
$env:TEMP='D:\Dev\tmp'; $env:TMP='D:\Dev\tmp'; $env:PIP_CACHE_DIR='D:\Dev\tmp\pip'
$env:JAVA_HOME='D:\Dev\tools\jdk-21.0.13.1+2'
$env:RUSTUP_HOME='D:\Dev\tools\rustup'; $env:CARGO_HOME='D:\Dev\tools\cargo'
$env:PATH="$env:JAVA_HOME\bin;D:\Dev\tools\cargo\bin;$env:PATH"
```

**One-time setup, then build** (from the clone, following its `docs/BUILD.md`): `scripts/build-local-host-tools.py --profile-id windows-x86_64-bitwig-6.1.10 --jar <bitwig>\bin\bitwig.jar --libs <bitwig>\bin\libs.jar --java <bitwig>\jre\bin\java.exe --javac <JDK>\bin\javac.exe`, then `scripts/device_preflight.py` and the device's `build.py` with `--compiler-inputs local/host-tools/windows-x86_64-bitwig-6.1.10/compiler-inputs.json --project-file <device>/bitwig-project.windows-6.1.10.json`. Compare the artifact's SHA-256 with `build/preflight/<project>/windows-6.1.10/report.json` before copying it into a Patchbay device folder.

**Verified 2026-12-18:** the unchanged demo (Blueprint Gain, artifact SHA-256 `a2345962…f26f1`) passed preflight, loaded through Patchbay 0.36.0-dev.17 with map pack 6.1.10 dev.15 and Framework: Nitro Devices 1.3.0-dev.3, and showed its panel on an audio track in Bitwig 6.1.10. Not run: the audio gain measurements and cold project recall from the blueprint's `BITWIG-TEST.md`.
