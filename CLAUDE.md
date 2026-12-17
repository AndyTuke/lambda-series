# λ-series: working rules

Build and test:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build && ctest --test-dir build --output-on-failure
```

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
