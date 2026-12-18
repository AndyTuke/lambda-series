// Runs the upstream Tides 2 code and the λ Ebb port side by side with identical inputs and
// reports the largest difference per case. Built twice by build_check.cmd: with precise maths
// (the port must match exactly) and with fast-math, as Bitwig compiles Nitro (small
// differences are expected and reported).
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "stmlib/utils/gate_flags.h"
#include "tides2/ramp_generator.h"

#include "ramp_generator.h"

using namespace stmlib;

namespace {

const float kSampleRate = 62500.0f;

// Ratio sets the check cycles through, including rows of the frequency-mode table.
const tides::Ratio kRatioSets[4][4] = {
  { { 1.0f, 1 }, { 0.5f, 2 }, { 0.333333f, 3 }, { 4.0f, 1 } },
  { { 1.0f, 1 }, { 1.0f, 1 }, { 1.0f, 1 }, { 1.0f, 1 } },
  { { 0.25f, 4 }, { 2.0f, 1 }, { 0.75f, 4 }, { 1.5f, 2 } },
  { { 0.0625f, 16 }, { 3.0f, 1 }, { 0.2f, 5 }, { 8.0f, 1 } },
};

tides::RampGenerator<4> upstream;

// The upstream generator is a template; pick the instance for the runtime settings.
template<tides::RampMode R, tides::OutputMode O, bool U>
void StepAs(float f0, const float* pw, GateFlags g, float ramp) {
  upstream.Step<R, O, tides::RANGE_CONTROL, U>(f0, pw, g, ramp);
}

template<tides::RampMode R, tides::OutputMode O>
void StepUse(bool use_ramp, float f0, const float* pw, GateFlags g, float ramp) {
  if (use_ramp) StepAs<R, O, true>(f0, pw, g, ramp); else StepAs<R, O, false>(f0, pw, g, ramp);
}

template<tides::RampMode R>
void StepOut(int output, bool use_ramp, float f0, const float* pw, GateFlags g, float ramp) {
  switch (output) {
    case 0: StepUse<R, tides::OUTPUT_MODE_GATES>(use_ramp, f0, pw, g, ramp); break;
    case 1: StepUse<R, tides::OUTPUT_MODE_AMPLITUDE>(use_ramp, f0, pw, g, ramp); break;
    case 2: StepUse<R, tides::OUTPUT_MODE_SLOPE_PHASE>(use_ramp, f0, pw, g, ramp); break;
    default: StepUse<R, tides::OUTPUT_MODE_FREQUENCY>(use_ramp, f0, pw, g, ramp); break;
  }
}

void StepUpstream(int ramp_mode, int output, bool use_ramp, float f0, const float* pw,
                  GateFlags g, float ramp) {
  switch (ramp_mode) {
    case 0: StepOut<tides::RAMP_MODE_AD>(output, use_ramp, f0, pw, g, ramp); break;
    case 1: StepOut<tides::RAMP_MODE_LOOPING>(output, use_ramp, f0, pw, g, ramp); break;
    default: StepOut<tides::RAMP_MODE_AR>(output, use_ramp, f0, pw, g, ramp); break;
  }
}

const char* kRampName[] = { "ad", "loop", "ar" };
const char* kOutputName[] = { "gates", "amplitude", "slopephase", "frequency" };

}  // namespace

int main() {
  const float roots[2] = { 0.125f / kSampleRate, 2.0f / kSampleRate };  // Low, Medium
  const size_t total = static_cast<size_t>(kSampleRate * 6.0f);
  double worst_case = 0.0;
  int cases = 0;

  for (int ramp_mode = 0; ramp_mode < 3; ++ramp_mode) {
    for (int output = 0; output < 4; ++output) {
      for (int use_ramp = 0; use_ramp < 2; ++use_ramp) {
        for (int range = 0; range < 2; ++range) {
          upstream.Init();
          ebb::rg_init();
          tides::Ratio next[4];
          double worst = 0.0;
          GateFlags gate = GATE_FLAG_LOW;
          float clock = 0.0f;
          // Sweep the frequency over two octaves around the root, up and down.
          for (size_t t = 0; t < total; ++t) {
            const float sweep = std::sin(6.2831853f * float(t) / float(total));
            const float f0 = roots[range] * std::pow(2.0f, 2.0f * sweep) * (range == 0 ? 40.0f : 4.0f);
            // A new ratio set every 0.75 s, and pulse widths that move slowly.
            const tides::Ratio* set = kRatioSets[(t / 46875) % 4];
            for (int i = 0; i < 4; ++i) next[i] = set[i];
            float pw[4];
            for (int i = 0; i < 4; ++i) {
              pw[i] = 0.5f + 0.49f * std::sin(0.0001f * float(t) * float(i + 1));
            }
            // Gates: high for 0.2 s every 0.5 s; the clock ramp runs at 1.3 Hz.
            gate = ExtractGateFlags(gate, (t % 31250) < 12500);
            clock += 1.3f / kSampleRate;
            if (clock >= 1.0f) clock -= 1.0f;

            upstream.set_next_ratio(next);
            StepUpstream(ramp_mode, output, use_ramp != 0, f0, pw, gate, clock);

            for (int i = 0; i < 4; ++i) {
              ebb::rg_next_ratio[i] = next[i].ratio;
              ebb::rg_next_q[i] = next[i].q;
              ebb::rg_pw[i] = pw[i];
            }
            ebb::rg_step(ramp_mode, output, use_ramp, f0, gate, clock);

            for (int i = 0; i < 4; ++i) {
              worst = std::fmax(worst, std::fabs(upstream.phase(i) - ebb::rg_phase[i]));
              worst = std::fmax(worst, std::fabs(upstream.frequency(i) - ebb::rg_frequency[i]));
            }
          }
          std::printf("%-5s %-11s %-5s %-6s max diff %.3g\n", kRampName[ramp_mode],
                      kOutputName[output], use_ramp ? "clock" : "free",
                      range == 0 ? "low" : "medium", worst);
          worst_case = std::fmax(worst_case, worst);
          ++cases;
        }
      }
    }
  }
  std::printf("ramp generator: %d cases, worst difference %.3g\n", cases, worst_case);
  return 0;
}
