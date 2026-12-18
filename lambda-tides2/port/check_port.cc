// Runs the upstream Tides 2 code and the λ Ebb port side by side with identical inputs and
// reports the largest difference per case. Built twice by build_check.cmd: with precise maths
// (the port must match exactly) and with fast-math, as Bitwig compiles Nitro (small
// differences are expected and reported).
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "stmlib/utils/gate_flags.h"
#include "tides2/ramp_generator.h"
#include "tides2/ramp_shaper.h"
#include "tides2/poly_slope_generator.h"

#include "ramp_generator.h"
#include "ramp_shaper.h"
#include "slope_generator.h"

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

double CheckRampGenerator() {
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
  return worst_case;
}

// The ramp shaper and waveshaper, fed by an upstream ramp generator so that the phases include
// the exact 0.5 and 1.0 the AR comparisons depend on.
tides::RampShaper up_shaper[4];
tides::RampWaveshaper up_waveshaper[4];

template<tides::RampMode R>
void ShapeUpstream(int i, float phase, float shift, float frequency, float pw, int row,
                   float fractional, float* slope, float* eoa, float* eor, float* shaped) {
  *slope = up_shaper[i].Slope<R, tides::RANGE_CONTROL>(phase, shift, frequency, pw);
  *eoa = up_shaper[i].EOA<R, tides::RANGE_CONTROL>(phase, frequency, pw);
  *eor = up_shaper[i].EOR<R, tides::RANGE_CONTROL>(phase, frequency, pw);
  *shaped = up_waveshaper[i].Shape<R>(*slope, &tides::lut_wavetable[row * 1025], fractional);
}

double CheckRampShaper() {
  const size_t total = static_cast<size_t>(kSampleRate * 6.0f);
  double worst_case = 0.0;
  for (int ramp_mode = 0; ramp_mode < 3; ++ramp_mode) {
    for (int output = 2; output < 4; ++output) {  // the modes that drive all four channels
      upstream.Init();
      for (int i = 0; i < 4; ++i) { up_shaper[i].Init(); up_waveshaper[i].Init(); }
      ebb::rs_init();
      double worst = 0.0;
      GateFlags gate = GATE_FLAG_LOW;
      for (size_t t = 0; t < total; ++t) {
        const float f0 = (8.0f + 6.0f * std::sin(0.00002f * float(t))) / kSampleRate;
        float pw[4];
        for (int i = 0; i < 4; ++i) {
          // The full range, so the pulse width is pushed against its limits.
          pw[i] = 0.5f + 0.5f * std::sin(0.00013f * float(t) * float(i + 1));
        }
        gate = ExtractGateFlags(gate, (t % 31250) < 12500);
        upstream.set_next_ratio(kRatioSets[(t / 46875) % 4]);
        StepUpstream(ramp_mode, output, false, f0, pw, gate, 0.0f);
        // Shape sweeps every row of the wavetable; the phase shift moves and sits at zero.
        const float shape = 5.4999f + 5.4999f * std::sin(0.00005f * float(t));
        const int row = static_cast<int>(shape);
        const float fractional = shape - float(row);
        for (int i = 0; i < 4; ++i) {
          const float shift = (t / 20000) % 3 == 0 ? 0.0f : 0.3f * std::sin(0.0003f * float(t) + i);
          const float phase = upstream.phase(i);
          const float frequency = upstream.frequency(i);
          float a[4];
          switch (ramp_mode) {
            case 0: ShapeUpstream<tides::RAMP_MODE_AD>(i, phase, shift, frequency, pw[i], row, fractional, &a[0], &a[1], &a[2], &a[3]); break;
            case 1: ShapeUpstream<tides::RAMP_MODE_LOOPING>(i, phase, shift, frequency, pw[i], row, fractional, &a[0], &a[1], &a[2], &a[3]); break;
            default: ShapeUpstream<tides::RAMP_MODE_AR>(i, phase, shift, frequency, pw[i], row, fractional, &a[0], &a[1], &a[2], &a[3]); break;
          }
          float b[4];
          b[0] = ebb::rs_slope(i, ramp_mode, phase, shift, frequency, pw[i]);
          b[1] = ebb::rs_eoa(ramp_mode, phase, pw[i]);
          b[2] = ebb::rs_eor(ramp_mode, phase, frequency);
          b[3] = ebb::ws_shape(i, ramp_mode, b[0], row, fractional);
          for (int k = 0; k < 4; ++k) worst = std::fmax(worst, std::fabs(a[k] - b[k]));
        }
      }
      std::printf("%-5s %-11s shaper max diff %.3g\n", kRampName[ramp_mode], kOutputName[output], worst);
      worst_case = std::fmax(worst_case, worst);
    }
  }
  std::printf("ramp shaper: 6 cases, worst difference %.3g\n", worst_case);
  return worst_case;
}

// The whole slope generator against upstream PolySlopeGenerator rendering one sample at a time.
// Every knob moves at its own rate across its full range, so the Slope skew, the Shape rows, the
// folder and the low-pass (Smoothness either side of the centre) and every ratio row are used.
// Three frequency spans: Low, Medium, and a high one where the anti-aliasing (Tame) cuts in.
tides::PolySlopeGenerator up_poly;

double CheckSlopeGenerator() {
  const float spans[3][2] = {
    { 0.125f / kSampleRate, 32.0f },   // Low: 0.125 Hz to 4 Hz
    { 2.0f / kSampleRate, 64.0f },     // Medium: 2 Hz to 128 Hz
    { 0.0005f, 100.0f },               // 31 Hz to 3.1 kHz, Tame active
  };
  const char* span_name[3] = { "low", "medium", "high" };
  const size_t total = static_cast<size_t>(kSampleRate * 6.0f);
  double worst_case = 0.0;
  int cases = 0;
  for (int ramp_mode = 0; ramp_mode < 3; ++ramp_mode) {
    for (int output = 0; output < 4; ++output) {
      for (int use_ramp = 0; use_ramp < 2; ++use_ramp) {
        for (int span = 0; span < 3; ++span) {
          up_poly.Init();
          ebb::sg_init();
          double worst = 0.0;
          GateFlags gate = GATE_FLAG_LOW;
          float clock = 0.0f;
          for (size_t t = 0; t < total; ++t) {
            const float tf = float(t);
            const float u = 0.5f + 0.5f * std::sin(6.2831853f * tf / float(total));
            const float f0 = spans[span][0] * std::pow(spans[span][1], u);
            const float pw = 0.5f + 0.5f * std::sin(0.00011f * tf);
            const float shape = 0.5f + 0.5f * std::sin(0.00007f * tf + 1.0f);
            const float smoothness = 0.5f + 0.5f * std::sin(0.00005f * tf + 2.0f);
            const float shift = 0.5f + 0.5f * std::sin(0.00017f * tf + 3.0f);
            gate = ExtractGateFlags(gate, (t % 31250) < 12500);
            clock += 1.3f / kSampleRate;
            if (clock >= 1.0f) clock -= 1.0f;

            tides::PolySlopeGenerator::OutputSample out;
            up_poly.Render(tides::RampMode(ramp_mode), tides::OutputMode(output),
                           tides::RANGE_CONTROL, f0, pw, shape, smoothness, shift, &gate,
                           use_ramp ? &clock : NULL, &out, 1);
            ebb::sg_render(ramp_mode, output, f0, pw, shape, smoothness, shift, gate,
                           use_ramp, clock);
            for (int i = 0; i < 4; ++i) {
              worst = std::fmax(worst, std::fabs(out.channel[i] - ebb::sg_out[i]));
            }
          }
          std::printf("%-5s %-11s %-5s %-6s slope max diff %.3g\n", kRampName[ramp_mode],
                      kOutputName[output], use_ramp ? "clock" : "free", span_name[span], worst);
          worst_case = std::fmax(worst_case, worst);
          ++cases;
        }
      }
    }
  }
  std::printf("slope generator: %d cases, worst difference %.3g\n", cases, worst_case);
  return worst_case;
}

}  // namespace

int main() {
  const double a = CheckRampGenerator();
  const double b = CheckRampShaper();
  const double c = CheckSlopeGenerator();
  std::printf("ALL: worst difference %.3g\n", std::fmax(std::fmax(a, b), c));
  return 0;
}
