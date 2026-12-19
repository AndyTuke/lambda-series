# Third-party licences

## Eurorack module firmware and stmlib

Source: https://github.com/pichenettes/eurorack, included unmodified as a git submodule in `third_party/eurorack`, with its `stmlib` submodule.

The DSP the λ-series devices are ported from is by Emilie Gillet, released by Mutable Instruments under the MIT licence. Each upstream source file carries its own copyright line (2012 to 2021). The notice below applies to all of it.

```
Copyright (c) Emilie Gillet.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```

### Other upstream material

- **GPL 3.0 modules (Edges, Grids, Branches):** not used so far. They are AVR code under GPLv3; a port would keep their GPL notices.
- The `test/` folders in upstream modules are not copied or built here (they are not needed).
- `stmlib/third_party/STM` (STMicroelectronics firmware libraries): not compiled and not shipped.
- **Hardware designs (CC BY-SA 3.0):** the λ Ebb panel symbols (`lambda-tides2/symbols/`) are cut from the Tides 2 front panel drawing (`tides2/hardware_design/panel/tides2.ai`, panel artwork by Émilie Gillet). They stay under CC BY-SA 3.0, not the AGPLv3; see that folder's README. Circuit models of the analogue modules would be derived from the hardware designs too, and would credit them the same way (see docs/modules.md).

## Bitwig and Patchbay

The devices are built with Bitwig Studio's own Nitro compiler from the user's licensed installation and load through Patchbay Mod Loader (MIT, by shaboogen). Neither is included in this repository. Any build tools taken from Polarity's Device Blueprints keep their own licences (some are GPL-3.0-only); they are listed here when added.
