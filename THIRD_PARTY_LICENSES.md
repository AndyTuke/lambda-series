# Third-party licences

## Eurorack module firmware and stmlib

Source: https://github.com/pichenettes/eurorack, included unmodified as a git submodule in `third_party/eurorack`, with its `stmlib` submodule.

The DSP used by the λ-series adapters is by Emilie Gillet, released by Mutable Instruments under the MIT licence. Each upstream source file carries its own copyright line (2012 to 2021). The notice below applies to all of it.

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

- **GPL 3.0 modules (Edges, Grids, Branches):** not used so far. They are AVR code under GPLv3, which is compatible with this project's AGPLv3 licence, so they may be ported in future; they would keep their GPL notices.
- The `test/` folders in upstream modules are not copied or built here (they are not needed).
- `stmlib/third_party/STM` (STMicroelectronics firmware libraries): not compiled and not shipped.
- **Hardware designs (CC BY-SA 3.0):** not used so far. Circuit models of the analogue modules would be derived from them and must credit the source (see docs/modules.md).

## JUCE

[JUCE](https://juce.com) is used under its **AGPLv3** option (no commercial licence). `clap-juce-extensions` (MIT) provides the CLAP format. The VST3 interface is built from JUCE's bundled VST3 SDK.

### Trademark

"Mutable Instruments" is a registered trademark. It is not used in any product name, plugin ID or marketing. Plugins use original names and credit the source as above.

## Build dependencies (added in a later step)

JUCE and clap-juce-extensions are build dependencies of the plugin shell and are not yet part of this repository. Their licences will be listed here when they are added.
