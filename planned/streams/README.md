# streams (placeholder)

**Status:** Planned: next

- **What it is:** Dual dynamics gate: envelope follower, vactrol-style gate, compressor, filter
- **Type:** modulator/effect
- **Origin:** digital-MIT
- **Upstream source:** `third_party/eurorack/streams`
- **Notes:** Needs audio inputs in the rate/block adapter (backlog).

Nothing is built here yet. This folder is a placeholder so every module has a home; see [docs/modules.md](../../docs/modules.md) for the plan.

**To build it:** run `python tools/new_adapter.py <upstream-folder> "<Working Title>"` (see [tools/adapter_template](../../tools/adapter_template/README.md)). That creates `lambda-<module>/` and removes this placeholder.
