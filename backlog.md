# Issues

**Tally (updated 2026-12-18): Open 5 · On Hold 1 · Closed 18 · Total 24**

**Status key:** ✅ Closed | 🔴 Open | 🟡 On Hold (deferred, blocked, or pending external action)

Test pass/fail tracking lives in [tests.md](tests.md), not this backlog. Use this file for bugs, features and audit findings only.

## 🔴 Open

**Open items are in recommended development order, not number order.** Work from the top; a new item goes on the top until it is ranked into place. On Hold and Closed stay highest number first. Rulings do not split an item into stage rows.

| # | Description | Status | Closed Build |
|---|---|---|---|
| 23 | **[nitro/modulator] Probe: can a Nitro modulator read the host beat position, tempo, play state and notes?** P1 · logged by Claude 2026-12-18 · Follow-on from the multi-output probe (closed). Probe the transport outport indices (15 is the known key-signature hash) with a core that writes the raw value to the output while tempo and play state change, then wire a note proxy to a Nitro event inport. Decides whether Tides 2, Marbles and Stages can lock to host tempo and take note clocks (#19), or need another route. See experiments 4 and 5 in docs/modulator-structure.md. · Needs: Andy to load each build in Bitwig 6.1.10 through Patchbay. | 🔴 Open | — |
| 19 | **[nitro/tides2] Tides 2 as a native Bitwig modulator.** P1 · logged by Claude 2026-12-18 · Port the Tides 2 slope generator to Nitro, check it offline against the upstream C++, lay the panel out as on the hardware, clock sources Free, Host tempo and Notes. Decide how four outputs reach Bitwig (separate modulators, a channel select, or several outputs). Notes in docs/modules.md. · Needs: #18. | 🔴 Open | — |
| 20 | **[nitro/marbles] Marbles as a native Bitwig modulator.** P2 · logged by Claude 2026-12-18 · Port the T and X/Y sections to Nitro with a fixed seed, the six preset scales and Deja vu; check offline against upstream; same clocking scheme. Decide whether the T gates are a Note FX. Notes in docs/modules.md. · Needs: #19 (shared clocking and multi-output pattern). | 🔴 Open | — |
| 21 | **[nitro/stages] Stages as a native Bitwig modulator.** P2 · logged by Claude 2026-12-18 · Port the segment generator (six channels, grouping rules, sequencer mode) to Nitro; check offline against upstream; note gate and host clock gate. Notes in docs/modules.md. · Needs: #19. | 🔴 Open | — |
| 9 | **[process] Add further stewards when there is work for them.** P3 · logged by Claude 2026-12-17 · Only the backlog steward exists. Tests, DSP review, architecture and docs stewards from the mu family are added when needed. The mu backlog-steward is also visible in sessions that include D:\Dev\mu\.claude as a working directory; do not call it from here. | 🔴 Open | — |

## 🟡 On Hold

| # | Description | Status | Closed Build |
|---|---|---|---|
| 16 | **[analogue] Circuit models of the analogue modules: licence check and first pick.** P3 · logged by Claude 2026-12-17 · Every analogue module ships Eagle schematics (third_party/eurorack/<module>/hardware_design/pcb), so they can be modelled; easy ones are Shades, Links, Blinds, Veils, Kinks; harder are Ripples, Blades, Shelves. The hardware files are CC-BY-SA-3.0 (share-alike); a model derived from the design should credit it and be checked for compatibility with AGPLv3 first. Not started. On hold 2026-12-18: not part of the Bitwig plan (Tides 2, Marbles, Stages). · Needs: Andy (go-ahead and which module first). | 🟡 On Hold | — |

Closed rows are in [backlog-closed.md](backlog-closed.md); the tally above counts both files.
