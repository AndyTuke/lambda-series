# peaks (placeholder)

**Status:** Planned: next

- **What it is:** Dual trigger converter: envelopes, LFOs, drum sounds, pulse tools
- **Type:** modulator
- **Origin:** digital-MIT
- **Upstream source:** `third_party/eurorack/peaks`
- **Notes:** Multi-function; each function can be a mode.

Nothing is built here yet. This folder is a placeholder so every module has a home; see [docs/modules.md](../../docs/modules.md) for the plan.

**To build it:** copy [`adapters/_template`](../_template/README.md) (or run `python tools/new_adapter.py`), fill in the DSP calls and parameters, add a smoke test, then add a plugin target in `plugin/CMakeLists.txt`.
