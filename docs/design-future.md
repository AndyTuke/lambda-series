# Unscheduled ideas

Ideas not yet scheduled. **Ask Andy before implementing any of them.** The standing check on all work: before and while changing anything structural, read this file and ask *"am I making these ideas easier or harder?"* Prefer the change that moves toward them; if a change makes one harder, say so and why first.

## Ideas

- **High-resolution modulation output.** Modulation outputs go out as 7-bit MIDI CC today, which is coarse in Bitwig. Options to test in a real host: a 14-bit CC pair (MSB/LSB), MIDI pitch bend (14-bit natively), and a Bitwig-only route (below). Keep the transport in one place (`ModuleProcessor::sendModOutputs`) so it can change without touching modules.
- **Free Bitwig version (not sold).** Polarity's Patchbay/Nitro route (github.com/polarity/bitwig-devices) lets custom modulators run inside Bitwig. Open questions: whether our C++ DSP can run there or must be rewritten; Bitwig's terms on modifying the program. Free, as-is, no support promise (Andy, 2026-12-17).
- **More modules.** Each upstream module becomes one product folder `lambda-<module>` (adapter, smoke test and plugin target). Which module next is Andy's choice.
- **Custom editors.** The shell uses JUCE's generic editor for now. A custom, consistent UI for the family comes later and needs a design decision from Andy.
- **One plugin hosting several modules.** The shell is generic, so a multi-module host plugin is possible later.
