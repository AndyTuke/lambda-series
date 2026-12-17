# Bitwig test: can pitch bend on several MIDI channels drive several targets?

The Poly Slope Generator plugin has four modulation outputs. By default each is sent as **MIDI pitch bend on its own channel** (output 1 on channel 1, output 2 on channel 2, and so on). Pitch bend is bipolar and 14-bit, so one mapping per target is enough. The alternative is a pair of CCs per output (see step 4).

What we need to find out, in order:

1. Does Bitwig let a modulator pick up the MIDI that a *plugin* sends out?
2. Does the MIDI modulator's pitch bend source work, and can it be set to one channel?
3. Can several outputs (channels 1 to 4) on one track each drive a different target?

## Set up

1. In Bitwig: Settings, Locations, Plug-in locations, add the folder
   `D:\Dev\lambda-series\build\plugin\lambda_poly_slope_artefacts\Release\VST3`
   and rescan. (If the plugin is missing, the folder needs a build first: `/build`.)
2. Make an instrument track. Add **Poly Slope Generator** first in the chain.
3. In the plugin set **Shift** to about 75% so the four outputs run out of phase. Leave the rest at the defaults (Control range, Looping, Slope/Phase): four LFOs at about 2 Hz.
4. **Turn the track's volume down.** The plugin's audio outputs carry the slow LFO as a signal; it is inaudible but can push speaker cones.
5. After the plugin, add any device with knobs, for example Filter+ or EQ+.

## Tests

| # | Do this | If it works you see |
|---|---|---|
| A | On a knob of the device after the plugin, add the **MIDI** modulator. Set its source to **Pitch Bend**, channel **1**. Map it to that knob. | The knob swings about twice a second. |
| B | Add a second **MIDI** modulator, Pitch Bend, channel **2**, mapped to a different knob. | Both knobs move, out of step with each other (Shift is at 75%). |
| C | Repeat for channels 3 and 4. | Four knobs, four different phases. |
| D | Set the plugin's **Mod output** parameter to **CC pair**. Make two **MIDI** modulators on one knob: CC **20** (amount positive) and CC **21** (amount negative). | The knob swings both ways around its centre. |
| E | Move the modulators to a device *before* the plugin, or on another track. | Tells us where Bitwig lets a modulator hear plugin MIDI. |

## What to report

- For A to D: works, does nothing, or works only partly (say how).
- If A does nothing: say whether the MIDI modulator shows any incoming activity at all, and try E.
- Anything odd: values stuck at one end, only one channel responding, jumps, stuck at centre.

## Notes

- An old forum report (Bitwig 3.x) says the pitch bend source could be configured but did not react to pitch bend from a keyboard. Current Bitwig may differ, which is why this needs a real test.
- Bitwig has a setting that converts pitch bend into note pitch expressions instead of MIDI. If pitch bend seems to be swallowed, check it is off for this track.
- Whatever works here decides the default transport, and whether the Bitwig-only route (see docs/design-future.md) is worth building.
