# Product template

A starting point for a new product folder (`lambda-<module>`). It is not part of the build. Create a real adapter from it with:

```
python tools/new_adapter.py <upstream-folder> "<Working Title>"
# example: python tools/new_adapter.py stages "Segment Generator"
```

That writes `lambda-<upstream-folder>/` with a header, a source file, a plugin entry (`plugin.cc`), a CMake file (adapter, smoke test and plugin target) and a smoke test, each marked with `TODO`, removes the module's `planned/` placeholder, and prints the one `add_subdirectory` line to add to the top-level CMakeLists.txt. The generated module builds and passes its smoke test as a silent placeholder, so you can add the DSP step by step.

## What to fill in

1. **DSP.** Compile the upstream sources the module needs into `lambda_<name>_dsp` (list them in the adapter's `CMakeLists.txt`: only signal code, never UI, drivers or settings). Fix upstream problems with compile flags, never by editing `third_party/eurorack`.
2. **`ModuleInfo`.** Parameters (stable ids), audio ports, modulation outputs (signed, -1..1), the native sample rate and block size of the upstream firmware.
3. **`process`.** Real-time safe: no allocation, locks or I/O. Use `lambda::MonoNotes` for gate and pitch from MIDI.
4. **Smoke test.** Output finite, audible, and the pitch or rate right (CLAUDE.md rule).
5. **Plugin target.** The `lambda_add_module_plugin(...)` block in the product's CMakeLists.txt (pick a unique plugin code) and its `plugin.cc`.
6. **Name.** An original working title, never the upstream module name.
