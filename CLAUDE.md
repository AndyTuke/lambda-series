# λ-series: working rules

These rules were first written by Claude in the scaffold commit (b0eca00), not chosen by the project owner. On 2026-12-17 the owner was walked through them and agreed to keep them. The licence is still undecided.

Build and test:

```
cmake -S . -B build -T ClangCL && cmake --build build --config Release && ctest --test-dir build -C Release --output-on-failure
```

On Windows the upstream DSP does not compile with MSVC, so build with clang-cl (`-T ClangCL`, from the Visual Studio component "C++ Clang tools for Windows"). On other platforms use `-DCMAKE_BUILD_TYPE=Release` with the default compiler.

## Rules

- `third_party/eurorack` is a pinned submodule. Never edit it. Fix upstream problems with CMake flags (for example the forced `-include cstdio` for Plaits), not patches.
- Desktop builds of upstream code need the `TEST` define. It is set on `lambda_stmlib` as PUBLIC.
- Never copy or build upstream `test/` folders (GPL headers). Never use the GPL modules: Edges, Grids, Branches.
- `core` and `adapters` stay JUCE-free. JUCE only goes in the plugin shell.
- Never use "Mutable Instruments" or an upstream module name in a product name, plugin ID, bundle ID or marketing. Source file names and credit lines may name the original.
- Parameter IDs in `ModuleInfo` are stable once released. Never rename them.
- Every adapter gets a smoke test that checks the audio is finite and audible and the pitch is right.
- Process code in `Module::process` must be real-time safe: no allocation, locks or I/O.

## Style for tasks

Keep tasks small and name the approach and limits up front. Do not leave builds or searches open-ended.
