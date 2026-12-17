# yarns (placeholder)

**Status:** Planned: later

- **What it is:** MIDI to CV interface: voices, arpeggiator, clock
- **Type:** MIDI utility
- **Origin:** digital-MIT
- **Upstream source:** `third_party/eurorack/yarns`
- **Notes:** Hardware-specific; useful parts are the note allocation and arp.

Nothing is built here yet. This folder is a placeholder so every module has a home; see [docs/modules.md](../../docs/modules.md) for the plan.

**To build it:** copy [`adapters/_template`](../_template/README.md) (or run `python tools/new_adapter.py`), fill in the DSP calls and parameters, add a smoke test, then add a plugin target in `plugin/CMakeLists.txt`.
