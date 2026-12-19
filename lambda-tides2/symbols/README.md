# Panel symbols (CC-BY-SA 3.0)

These SVG files are cut, unaltered in shape, from the printed ("impression") layer of the Tides 2 front panel drawing, `third_party/eurorack/tides2/hardware_design/panel/tides2.ai`, by `lambda-tides2/tools/panel_symbols.py`.

**Attribution:** panel artwork by Émilie Gillet (Mutable Instruments), from github.com/pichenettes/eurorack, licensed under Creative Commons Attribution-ShareAlike 3.0 (CC-BY-SA 3.0, https://creativecommons.org/licenses/by-sa/3.0/). These files, and any change made to them, are under the same licence. They are not covered by the AGPLv3 that covers the λ-series code.

What was taken: the mode discs (with their knocked-out pictograms and their printed colours) and the scale marks around the Shape, Slope and Smoothness knobs. Not taken: the logo, wordmark, lettering, guide lines, output digits and the wave band.

`symbols.json` gives each symbol's box on the original panel (millimetres from the top-left) and its printed colour. Regenerate with:

```
python lambda-tides2/tools/panel_symbols.py third_party/eurorack/tides2/hardware_design/panel/tides2.ai --write lambda-tides2/symbols
```
