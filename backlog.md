# Issues

**Tally (updated 2026-12-17): Open 9 · On Hold 1 · Closed 2 · Total 12**

**Status key:** ✅ Closed | 🔴 Open | 🟡 On Hold (deferred, blocked, or pending external action)

Test pass/fail tracking lives in [tests.md](tests.md), not this backlog. Use this file for bugs, features and audit findings only.

## 🔴 Open

**Open items are in recommended development order, not number order.** Work from the top; a new item goes on the top until it is ranked into place. On Hold and Closed stay highest number first. Rulings do not split an item into stage rows.

| # | Description | Status | Closed Build |
|---|---|---|---|
| 11 | **[plugin/validation] Run pluginval on the VST3 and fix what it finds.** P2 · logged by Claude 2026-12-17 · A DAW-free check of the plugin against the standard open-source validator (pluginval, strictness 5): scan, state recall, parameter and bus handling, automation, repeated prepare. The validator is downloaded to the session scratch folder but was not run (blocked in this session). Not run. · Needs: Andy to allow the run, or run it himself. | 🔴 Open | — |
| 1 | **[plugin/hosts] Check Macro Oscillator in real DAWs.** P1 · logged by Claude 2026-12-17 · The VST3, CLAP and Standalone build and the host-style test passes, but nothing has been loaded in a real host. Check Bitwig, Reaper and one more: loads, notes play, all knobs respond, latency is compensated, project reload restores the sound. Not run. · Needs: Andy at the PC (manual smoke plan in tests.md). | 🔴 Open | — |
| 2 | **[licence] Decide the JUCE licence route and the licence for our own code.** P1 · logged by Claude 2026-12-17 · JUCE is AGPLv3 or a paid commercial licence. Selling closed-source plugins needs the commercial licence (or releasing our source under AGPL). The mu family already uses JUCE, so Andy may already hold a licence that covers this. Our own code's licence is also undecided. Gates any public release. · Needs: Andy. | 🔴 Open | — |
| 4 | **[plugin/mod-out] Higher-resolution modulation output than 7-bit CC.** P2 · logged by Claude 2026-12-17 · Modulation outputs are sent as 7-bit CC (CC 20 up, change-only), which is coarse in Bitwig. Test what Bitwig accepts as a modulation source: a 14-bit CC pair or pitch bend. Plaits has no modulation outputs, so this needs a module that does (envelope or LFO type) to test. Transport is isolated in ModuleProcessor::sendModOutputs. · Needs: a module with mod outputs, Andy at Bitwig. | 🔴 Open | — |
| 5 | **[plugin/editor] Custom editor.** P2 · logged by Claude 2026-12-17 · The plugin uses JUCE's generic editor (a plain list of sliders). A designed, consistent UI for the family needs a design decision. · Needs: Andy (look and feel). | 🔴 Open | — |
| 6 | **[modules] Choose and add the next module adapter.** P2 · logged by Claude 2026-12-17 · Each upstream module is one adapter in adapters/<module> plus a small plugin target. Which module is next is a product choice. Effect-type modules also need audio inputs in the rate/block adapter (see the P3 row). · Needs: Andy. | 🔴 Open | — |
| 7 | **[plugin/audio] Main output is mono.** P3 · logged by Claude 2026-12-17 · The main output bus is mono (the Plaits main port), with Aux as an optional second mono bus. Many hosts expect stereo; decide whether to offer a stereo main (duplicate or pan) or a stereo pair of Main and Aux. | 🔴 Open | — |
| 8 | **[core/adapter] Audio inputs, and parameter smoothing within a host block.** P3 · logged by Claude 2026-12-17 · RateBlockAdapter has no audio input path yet (needed for effect modules) and holds parameter values for a whole host block, so fast automation steps once per block. Not built; do both when the first effect module is added. | 🔴 Open | — |
| 9 | **[process] Add further stewards when there is work for them.** P3 · logged by Claude 2026-12-17 · Only the backlog steward exists. Tests, DSP review, architecture and docs stewards from the mu family are added when needed. The mu backlog-steward is also visible in sessions that include D:\Dev\mu\.claude as a working directory; do not call it from here. | 🔴 Open | — |

## 🟡 On Hold

| # | Description | Status | Closed Build |
|---|---|---|---|
| 10 | **[bitwig] Free Bitwig version through Patchbay/Nitro.** P3 · logged by Claude 2026-12-17 (Andy: free, as-is, never sold) · Would remove the 7-bit CC limit for Bitwig users. Open questions: whether our C++ DSP can run in the Nitro format or must be rewritten, and Bitwig's terms on modifying the program. Investigate after the standard plugins are checked in real hosts (likely needs Opus). Details in docs/design-future.md. | 🟡 On Hold | — |

Closed rows are in [backlog-closed.md](backlog-closed.md); the tally above counts both files.
