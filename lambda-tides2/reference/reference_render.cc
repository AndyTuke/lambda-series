// Reference renders of the upstream slope generator, for checking the Nitro port.
//
// Calls the upstream PolySlopeGenerator the way the firmware does (tides2/tides.cc,
// FillBuffer) for a fixed set of cases, and writes each case as raw little-endian
// float32 frames of {gate, out1, out2, out3, out4}. The Nitro port is compared with
// these files by port/compare_reference.cc (port/build_compare.cmd). Upstream code: MIT, Emilie Gillet (see
// third_party/eurorack/tides2). Build with build_reference.cmd; needs MSVC.
//
//   reference_render.exe <out dir> [block size]    (default block 8, as on the hardware)
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "stmlib/dsp/units.h"
#include "stmlib/utils/gate_flags.h"
#include "tides2/poly_slope_generator.h"

using namespace stmlib;
using namespace tides;

static const float kSampleRate = 62500.0f;  // the firmware's rate (tides2/tides.cc)
static const float kRoot[3] = { 0.125f / kSampleRate, 2.0f / kSampleRate,
                                130.81f / kSampleRate };

static const char* kRampName[] = { "ad", "loop", "ar" };
static const char* kOutputName[] = { "gates", "amplitude", "slopephase", "frequency" };
static const char* kRangeName[] = { "low", "medium" };  // the first version has no audio range

struct Params {
  const char* name;
  float transposition;  // semitones, as the Frequency knob plus FM (0 = the range's root)
  float slope, shape, smoothness, shift;
};

// A few settings that exercise the taper, the folder and the filter.
static const Params kParams[] = {
  { "a", 0.0f, 0.5f, 0.5f, 0.5f, 0.5f },
  { "b", 12.0f, 0.2f, 0.8f, 0.3f, 0.7f },
  { "c", -12.0f, 0.8f, 0.2f, 0.75f, 0.3f },
};

// A gate pattern: the gate is high for `on` samples every `period`, from sample 0.
static void Gates(std::vector<GateFlags>* flags, size_t total, size_t period, size_t on) {
  flags->resize(total);
  GateFlags previous = GATE_FLAG_LOW;
  for (size_t i = 0; i < total; ++i) {
    bool high = (i % period) < on;
    previous = ExtractGateFlags(previous, high);
    (*flags)[i] = previous;
  }
}

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "usage: reference_render <out dir> [block size]\n");
    return 2;
  }
  const std::string dir = argv[1];
  const size_t block = argc > 2 ? static_cast<size_t>(std::atoi(argv[2])) : 8;
  const size_t seconds = 4;
  int written = 0;

  for (int ramp = 0; ramp < RAMP_MODE_LAST; ++ramp) {
    for (int output = 0; output < OUTPUT_MODE_LAST; ++output) {
      for (int range = 0; range < 2; ++range) {
        for (const Params& p : kParams) {
          const bool half_speed = output >= OUTPUT_MODE_SLOPE_PHASE;
          const float rate = half_speed ? kSampleRate * 0.5f : kSampleRate;
          const size_t total = static_cast<size_t>(rate * seconds) / block * block;
          PolySlopeGenerator generator;
          generator.Init();

          std::vector<GateFlags> gates;
          // Looping runs free; AD and AR need gates (a 250 ms gate every second).
          if (ramp == RAMP_MODE_LOOPING) {
            gates.assign(total, GATE_FLAG_LOW);
          } else {
            Gates(&gates, total, static_cast<size_t>(rate), static_cast<size_t>(rate * 0.25f));
          }

          float frequency = kRoot[range] * SemitonesToRatio(p.transposition);
          if (half_speed) frequency *= 2.0f;

          char file[256];
          std::snprintf(file, sizeof(file), "%s/%s_%s_%s_%s_b%zu.f32", dir.c_str(),
                        kRampName[ramp], kOutputName[output], kRangeName[range], p.name, block);
          FILE* f = std::fopen(file, "wb");
          if (!f) { std::fprintf(stderr, "cannot write %s\n", file); return 1; }

          std::vector<PolySlopeGenerator::OutputSample> out(block);
          for (size_t i = 0; i < total; i += block) {
            generator.Render(RampMode(ramp), OutputMode(output),
                             RANGE_CONTROL,  // Low and Medium share this; the range only sets the root frequency
                             frequency, p.slope, p.shape, p.smoothness, p.shift,
                             &gates[i], NULL, out.data(), block);
            for (size_t j = 0; j < block; ++j) {
              float frame[5] = { (gates[i + j] & GATE_FLAG_HIGH) ? 1.0f : 0.0f,
                                 out[j].channel[0], out[j].channel[1],
                                 out[j].channel[2], out[j].channel[3] };
              std::fwrite(frame, sizeof(float), 5, f);
            }
          }
          std::fclose(f);
          ++written;
        }
      }
    }
  }
  std::printf("wrote %d files to %s (block %zu)\n", written, dir.c_str(), block);
  return 0;
}
