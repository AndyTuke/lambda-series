# tides (placeholder)

**Status:** Planned: later

- **What it is:** Tidal modulator (original 2013): 2 outputs, ramp/LFO
- **Type:** modulator
- **Origin:** digital-MIT
- **Upstream source:** `third_party/eurorack/tides`
- **Notes:** Older sibling of tides2; may fold in as a mode of the Poly Slope Generator.

Nothing is built here yet. This folder is a placeholder so every module has a home; see [docs/modules.md](../../docs/modules.md) for the plan.

**To build it:** copy [`adapters/_template`](../_template/README.md) (or run `python tools/new_adapter.py`), fill in the DSP calls and parameters, add a smoke test, then add a plugin target in `plugin/CMakeLists.txt`.
