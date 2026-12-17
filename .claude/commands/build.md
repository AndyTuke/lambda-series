Build and test λ-series. Windows only for now.

## Sequence

0. **Source checks first:** `pwsh tests/scripts/check-comment-refs.ps1 -Quiet` and `pwsh tests/scripts/check-boundaries.ps1`. A FAIL is fixed before building.
1. **Set `JUCE_PATH`** to the shared JUCE checkout (`D:\JUCE`, the same one the mu family uses; its version must match `juce-version.txt`). Never copy JUCE into this repo.
2. **Reconfigure first, always:** `cmake -S . -B build -T ClangCL` (the upstream DSP does not compile with MSVC; clang-cl comes from the Visual Studio component "C++ Clang tools for Windows").
3. **Build from the PowerShell tool**, never Git Bash (it rewrites `/m` into a path and MSBuild builds nothing):
   `cmake --build build --config Release -- /m`
   For quick iteration build only the touched target (for example `--target lambda_rate_block_test`). Plugin builds are slow; build them when a change touches `plugin/` or the shell.
4. **Test:** `ctest --test-dir build -C Release --output-on-failure`. Check the exit code, not just that it started.
5. **Never build on C:.** Builds live in `D:\Dev\lambda-series\build`.

## Report

Say what was built, the test result (counts), and the project version from `CMakeLists.txt`. Hand any compiler warnings to the `backlog-steward` to log. Then ask it for the next task and keep going (see CLAUDE.md, "Working pace").
