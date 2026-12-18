# Reference renders for the Tides 2 port

`reference_render.cc` calls the upstream `PolySlopeGenerator` (third_party/eurorack, MIT, Emilie Gillet) the way the firmware does (`tides2/tides.cc`, `FillBuffer`) and writes raw little-endian float32 frames of `{gate, out1, out2, out3, out4}`, one file per case. The Nitro port is compared with these files.

**Build and run** (Visual Studio C++ tools, everything written to the git-ignored `lambda-tides2/build`):

```
lambda-tides2\reference\build_reference.cmd
lambda-tides2\build\reference_render.exe lambda-tides2\build\ref_b8 8     (the hardware's block size)
lambda-tides2\build\reference_render.exe lambda-tides2\build\ref_b1 1     (one sample at a time, as Bitwig runs a modulator)
```

Cases: 3 ramp modes (AD, looping, AR) x 4 output modes x 2 ranges (Low and Medium; the audio range is not in the first version) x 3 parameter sets = 72 files of 4 seconds each (at 62.5 kHz, or 31.25 kHz for the two half-rate output modes). A gate of 250 ms every second drives AD and AR; looping runs free.

**What is known so far (2026-12-18)**
- The upstream output depends on the block size only through a start-up glide: the generator initialises its frequency at 0.01 and interpolates to the real value across the first block, which leaves a constant phase offset (about 0.7 on a looping ramp at 8-sample blocks, none at 1-sample blocks). After that the shapes are the same, only offset. Compare the port against the block 1 render, or against block 8 with the start-up samples skipped and the phase offset removed.
- The Shift knob centred silences the amplitude output mode, as the brief says.
