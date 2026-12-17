# Issues

**Tally (updated 2026-12-17): Open 10 · On Hold 1 · Closed 7 · Total 18**

**Status key:** ✅ Closed | 🔴 Open | 🟡 On Hold (deferred, blocked, or pending external action)

Test pass/fail tracking lives in [tests.md](tests.md), not this backlog. Use this file for bugs, features and audit findings only.

## 🔴 Open

**Open items are in recommended development order, not number order.** Work from the top; a new item goes on the top until it is ranked into place. On Hold and Closed stay highest number first. Rulings do not split an item into stage rows.

| # | Description | Status | Closed Build |
|---|---|---|---|
| 1 | **[plugin/hosts] Check Macro Oscillator in real DAWs.** P1 · logged by Claude 2026-12-17 · The VST3 and CLAP build and the host-style test passes, but nothing has been loaded in a real host. Check Bitwig, Reaper and one more: loads, notes play, all knobs respond, latency is compensated, project reload restores the sound. Not run. · Needs: Andy at the PC (manual smoke plan in tests.md; pitch bend test sheet in docs/bitwig-modulation-test.md). | 🔴 Open | — |
| 4 | **[plugin/mod-out] Find out how modulation outputs can reach Bitwig, and fix the transport.** P1 · logged by Claude 2026-12-17 · A CC is 0 to 127 and cannot be bipolar, so outputs are now signed (-1..1) and sent by default as MIDI pitch bend (bipolar, 14-bit), one MIDI channel per output, or as a pair of CCs (positive and negative part) chosen by the plugin's Mod output parameter. Both are built and unit-tested; neither is tried in a real host. Open questions: does Bitwig's MIDI modulator hear MIDI sent by a plugin, does its pitch bend source work and select a channel, can four channels on one track drive four targets. Test sheet: docs/bitwig-modulation-test.md. Not run in Bitwig. · Needs: Andy at Bitwig; the result decides the default transport and whether the Bitwig-only route is worth building. | 🔴 Open | — |
| 14 | **[licence] Apply AGPLv3 properly before any binary is shared.** P2 · logged by Claude 2026-12-17 · Andy will not buy a JUCE licence, so the project is AGPLv3 (LICENSE added, docs updated). Still to do: licence notice in our source files and the plugin's About/credits, and the source (this repo) must be available to anyone who receives a binary, so the repo goes public or source is offered at the first release. Also worth checking why mu's LICENSE is GPLv3 while it uses JUCE. · Needs: Andy decides when the repo goes public. | 🔴 Open | — |
| 6 | **[modules] Build the next modulator adapters.** P2 · logged by Claude 2026-12-17 · Order from Andy 2026-12-17: Plaits, Tides, Stages (all done), then the other modulators: Marbles, Peaks, Streams, Frames. Every module now has a placeholder folder and a roadmap (docs/modules.md); adapters start from adapters/_template with tools/new_adapter.py (tested). Clocked modules reuse the shared clocking pieces (#17). Streams needs audio inputs in the rate/block adapter. · Stages is built (Segment Generator plugin, gates from notes or host clock; more gate options listed in adapters/stages/README.md). � Needs: nothing blocking; next is Marbles. | 🔴 Open | — |
| 16 | **[analogue] Circuit models of the analogue modules: licence check and first pick.** P3 · logged by Claude 2026-12-17 · Every analogue module ships Eagle schematics (third_party/eurorack/<module>/hardware_design/pcb), so they can be modelled; easy ones are Shades, Links, Blinds, Veils, Kinks; harder are Ripples, Blades, Shelves. The hardware files are CC-BY-SA-3.0 (share-alike); a model derived from the design should credit it and be checked for compatibility with AGPLv3 first. Not started. · Needs: Andy (go-ahead and which module first). | 🔴 Open | — |
| 5 | **[plugin/editor] Custom editor.** P2 · logged by Claude 2026-12-17 · The plugin uses JUCE's generic editor (a plain list of sliders). A designed, consistent UI for the family needs a design decision. · Needs: Andy (look and feel). | 🔴 Open | — |
| 7 | **[plugin/audio] Main output is mono.** P3 · logged by Claude 2026-12-17 · The main output bus is mono (the Plaits main port), with Aux as an optional second mono bus. Many hosts expect stereo; decide whether to offer a stereo main (duplicate or pan) or a stereo pair of Main and Aux. | 🔴 Open | — |
| 8 | **[core/adapter] Audio inputs, and parameter smoothing within a host block.** P3 · logged by Claude 2026-12-17 · RateBlockAdapter has no audio input path yet (needed for effect modules) and holds parameter values for a whole host block, so fast automation steps once per block. Not built; do both when the first effect module is added. | 🔴 Open | — |
| 15 | **[tides2] Fold the original Tides in, and a trigger-from-notes option while synced.** P3 · logged by Claude 2026-12-17 · Tempo sync and the note-on clock are done (#17). Left: the original Tides (tides/) as a mode, and letting notes retrigger the cycle while the host clock runs (today the clock alone drives it, as on the hardware). Not built. | 🔴 Open | — |
| 9 | **[process] Add further stewards when there is work for them.** P3 · logged by Claude 2026-12-17 · Only the backlog steward exists. Tests, DSP review, architecture and docs stewards from the mu family are added when needed. The mu backlog-steward is also visible in sessions that include D:\Dev\mu\.claude as a working directory; do not call it from here. | 🔴 Open | — |

## 🟡 On Hold

| # | Description | Status | Closed Build |
|---|---|---|---|
| 10 | **[bitwig] Free Bitwig version through Patchbay/Nitro.** P3 · logged by Claude 2026-12-17 (Andy: free, as-is, never sold) · Would remove the 7-bit CC limit for Bitwig users. Open questions: whether our C++ DSP can run in the Nitro format or must be rewritten, and Bitwig's terms on modifying the program. Investigate after the standard plugins are checked in real hosts (likely needs Opus). Details in docs/design-future.md. | 🟡 On Hold | — |

Closed rows are in [backlog-closed.md](backlog-closed.md); the tally above counts both files.
