# rings (placeholder)

**Status:** Planned: later

- **What it is:** Resonator: modal, sympathetic strings, modulated string models
- **Type:** instrument/effect
- **Origin:** digital-MIT
- **Upstream source:** `third_party/eurorack/rings`
- **Notes:** Audio input and strum triggers.

Nothing is built here yet. This folder is a placeholder so every module has a home; see [docs/modules.md](../../docs/modules.md) for the plan.

**To build it:** copy [`adapters/_template`](../_template/README.md) (or run `python tools/new_adapter.py`), fill in the DSP calls and parameters, add a smoke test, then add a plugin target in `plugin/CMakeLists.txt`.
