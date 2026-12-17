# yarns (placeholder)

**Status:** Planned: later

- **What it is:** MIDI to CV interface: voices, arpeggiator, clock
- **Type:** MIDI utility
- **Origin:** digital-MIT
- **Upstream source:** `third_party/eurorack/yarns`
- **Notes:** Hardware-specific; useful parts are the note allocation and arp.

Nothing is built here yet. This folder is a placeholder so every module has a home; see [docs/modules.md](../../docs/modules.md) for the plan.

**To build it:** run `python tools/new_adapter.py <upstream-folder> "<Working Title>"` (see [tools/adapter_template](../../tools/adapter_template/README.md)). That creates `lambda-<module>/` and removes this placeholder.
