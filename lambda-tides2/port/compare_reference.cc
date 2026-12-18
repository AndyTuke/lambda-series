// Compares the λ Ebb port with the recorded reference renders (reference/reference_render.cc).
//
// For each of the 72 cases, rebuilds the same inputs the reference renderer used (frequency,
// knobs, the gate pattern, half speed for the slope/phase and frequency modes), runs the port
// one sample at a time and compares every frame with the file: the gate column and the four
// outputs. Against the block-1 renders the port must match exactly with precise maths. The
// block-8 renders (the hardware's block size) are compared too, to show how much the block size
// alone changes: upstream glides each knob across a block, the port moves it every sample.
//
//   compare_reference.exe <reference dir> <block size of the files>
//
// The frequency is computed here as the reference did (stmlib SemitonesToRatio); the device's
// own knob-to-frequency mapping is checked separately when it is built.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "stmlib/dsp/units.h"
#include "stmlib/utils/gate_flags.h"

#include "ramp_generator.h"
#include "ramp_shaper.h"
#include "slope_generator.h"

using namespace stmlib;

namespace {

const float kSampleRate = 62500.0f;
const float kRoot[2] = { 0.125f / kSampleRate, 2.0f / kSampleRate };
const char* kRampName[] = { "ad", "loop", "ar" };
const char* kOutputName[] = { "gates", "amplitude", "slopephase", "frequency" };
const char* kRangeName[] = { "low", "medium" };

struct Params {
  const char* name;
  float transposition;
  float slope, shape, smoothness, shift;
};

// Must stay the same as kParams in reference_render.cc.
const Params kParams[] = {
  { "a", 0.0f, 0.5f, 0.5f, 0.5f, 0.5f },
  { "b", 12.0f, 0.2f, 0.8f, 0.3f, 0.7f },
  { "c", -12.0f, 0.8f, 0.2f, 0.75f, 0.3f },
};

// The first block of upstream at a block size above 1, for the "start-up emulated" comparison:
// upstream starts its glides at frequency 0.01 and every other knob at 0 and moves them to the
// targets across the first block, and filters the block with the frequency at its end. This
// copies that (the conditioning is sg_render's), so that what remains after it is only the
// block size's effect on the rest of the render.
void FirstBlockAsUpstream(int ramp, int output, float frequency, float pw, float shape,
                          float smoothness, float shift, const GateFlags* gates, size_t block,
                          float* out) {
  frequency = fminf(frequency, 0.25f);
  if (pw < 0.5f) pw = 0.5f + 0.6f * (pw - 0.5f) / (fabsf(pw - 0.5f) + 0.1f);
  const float slope = 3.0f + fabsf(pw - 0.5f) * 5.0f;
  const float shape_amount = fabsf(shape - 0.5f) * 2.0f;
  const float att = ebb::sg_tame(frequency, slope, 16.0f);
  shape = 0.5f + (shape - 0.5f) * att;
  if (smoothness > 0.5f) {
    smoothness = 0.5f + (smoothness - 0.5f) *
        ebb::sg_tame(frequency, slope * (3.0f + shape_amount * att * 5.0f), 12.0f);
  }
  // ParameterInterpolator: increment = (target - start) / size, value += increment.
  const float n = float(block);
  float v_f = 0.01f, v_pw = 0.0f, v_shift = 0.0f, v_shape = 0.0f, v_fold = 0.0f;
  const float i_f = (frequency - v_f) / n;
  const float i_pw = (pw - v_pw) / n;
  const float i_shift = ((2.0f * shift - 1.0f) - v_shift) / n;
  const float i_shape = ((shape * 5.9999f + 5.0f) - v_shape) / n;
  const float i_fold = (std::max(2.0f * (smoothness - 0.5f), 0.0f) - v_fold) / n;
  for (size_t k = 0; k < block; ++k) {
    v_f += i_f; v_pw += i_pw; v_shift += i_shift; v_shape += i_shape; v_fold += i_fold;
    // Hand the glided values to the port's render as targets it reaches in one step. The knob
    // values it takes are mapped back from them: shift and shape are linear, fold is
    // 2 * (smoothness - 0.5) above the centre.
    const float smooth_for_fold = v_fold > 0.0f ? 0.5f + 0.5f * v_fold : smoothness;
    // Upstream picks the frequency mode's ratio row from the raw Shift knob, not the glide;
    // in that mode the glided Shift is used for nothing else, so the raw knob is passed.
    const float shift_in = output == ebb::OUT_FREQUENCY ? shift : (v_shift + 1.0f) * 0.5f;
    ebb::sg_render_internal(ramp, output, v_f, v_pw, (v_shape - 5.0f) / 5.9999f,
                            smooth_for_fold, shift_in, gates[k], 0, 0.0f);
    for (int c = 0; c < 4; ++c) out[k * 4 + c] = ebb::sg_out[c];
  }
  if (smoothness < 0.5f) {
    float ratio = smoothness * 2.0f;
    ratio *= ratio;
    ratio *= ratio;
    const int last = output == ebb::OUT_GATES ? 1 : 4;
    float f[4];
    for (int i = 0; i < last; ++i) {
      f[i] = ebb::rg_frequency[output == ebb::OUT_FREQUENCY ? i : 0] * 0.5f;
      f[i] += (1.0f - f[i]) * ratio;
    }
    for (size_t k = 0; k < block; ++k) {
      for (int i = 0; i < last; ++i) {
        ebb::sg_lp1[i] += f[i] * (out[k * 4 + i] - ebb::sg_lp1[i]);
        ebb::sg_lp2[i] += f[i] * (ebb::sg_lp1[i] - ebb::sg_lp2[i]);
        out[k * 4 + i] = ebb::sg_lp2[i];
      }
    }
  }
}

bool ReadFrames(const std::string& path, std::vector<float>* data) {
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return false;
  std::fseek(f, 0, SEEK_END);
  const long bytes = std::ftell(f);
  std::fseek(f, 0, SEEK_SET);
  data->resize(static_cast<size_t>(bytes) / sizeof(float));
  const size_t got = std::fread(data->data(), sizeof(float), data->size(), f);
  std::fclose(f);
  return got == data->size() && data->size() % 5 == 0;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) {
    std::fprintf(stderr, "usage: compare_reference <reference dir> <block size>\n");
    return 2;
  }
  const std::string dir = argv[1];
  const size_t block = static_cast<size_t>(std::atoi(argv[2]));
  // With block > 1 the first block is rendered as upstream does it (FirstBlockAsUpstream).
  const bool emulate_start = block > 1;
  double worst_case = 0.0;
  double worst_late = 0.0;  // ignoring the first 0.1 s, where the block-8 start-up glide sits
  int cases = 0;

  for (int ramp = 0; ramp < 3; ++ramp) {
    for (int output = 0; output < 4; ++output) {
      for (int range = 0; range < 2; ++range) {
        for (const Params& p : kParams) {
          char file[256];
          std::snprintf(file, sizeof(file), "%s/%s_%s_%s_%s_b%zu.f32", dir.c_str(),
                        kRampName[ramp], kOutputName[output], kRangeName[range], p.name, block);
          std::vector<float> ref;
          if (!ReadFrames(file, &ref)) {
            std::fprintf(stderr, "cannot read %s\n", file);
            return 1;
          }
          const size_t total = ref.size() / 5;

          const bool half_speed = output >= ebb::OUT_SLOPE_PHASE;
          const float rate = half_speed ? kSampleRate * 0.5f : kSampleRate;
          const size_t period = static_cast<size_t>(rate);
          const size_t on = static_cast<size_t>(rate * 0.25f);
          float frequency = kRoot[range] * SemitonesToRatio(p.transposition);
          if (half_speed) frequency *= 2.0f;

          ebb::sg_init();
          GateFlags gate = GATE_FLAG_LOW;
          double worst = 0.0;
          double late = 0.0;
          int gate_errors = 0;
          std::vector<float> port(total * 4);
          std::vector<GateFlags> gates(total);
          for (size_t i = 0; i < total; ++i) {
            if (ramp != ebb::RAMP_LOOPING) gate = ExtractGateFlags(gate, (i % period) < on);
            gates[i] = gate;
          }
          if (emulate_start) {
            FirstBlockAsUpstream(ramp, output, frequency, p.slope, p.shape, p.smoothness,
                                 p.shift, gates.data(), block, port.data());
          }
          for (size_t i = 0; i < total; ++i) {
            gate = gates[i];
            const float gate_level = (gate & GATE_FLAG_HIGH) ? 1.0f : 0.0f;
            if (gate_level != ref[i * 5]) ++gate_errors;
            if (!(emulate_start && i < block)) {
              ebb::sg_render(ramp, output, frequency, p.slope, p.shape, p.smoothness, p.shift,
                             gate, 0, 0.0f);
              for (int c = 0; c < 4; ++c) port[i * 4 + c] = ebb::sg_out[c];
            }
            for (int c = 0; c < 4; ++c) {
              const double d = std::fabs(double(port[i * 4 + c]) - double(ref[i * 5 + 1 + c]));
              worst = std::fmax(worst, d);
              if (i >= static_cast<size_t>(rate * 0.1f)) late = std::fmax(late, d);
            }
          }
          // Is what is left a shift in time? From 1.1 s (past the first gate) find the lag of
          // up to 64 samples that makes the two closest, and how close that is.
          int best_lag = 0;
          double best = 1e9;
          const size_t from = static_cast<size_t>(rate * 1.1f) + 64;
          const size_t to = total - 64;
          for (int lag = -64; lag <= 64; ++lag) {
            double m = 0.0;
            for (size_t i = from; i < to && m < best; ++i) {
              for (int c = 0; c < 4; ++c) {
                m = std::fmax(m, std::fabs(double(port[(i + lag) * 4 + c]) -
                                           double(ref[i * 5 + 1 + c])));
              }
            }
            if (m < best) { best = m; best_lag = lag; }
          }
          std::printf("%-5s %-11s %-6s %s  max diff %-10.3g after 0.1 s %-10.3g"
                      "best lag %3d: %-10.3g%s\n",
                      kRampName[ramp], kOutputName[output], kRangeName[range], p.name, worst,
                      late, best_lag, best, gate_errors ? "  GATE MISMATCH" : "");
          if (gate_errors) worst = 1e9;
          worst_case = std::fmax(worst_case, worst);
          worst_late = std::fmax(worst_late, late);
          ++cases;
        }
      }
    }
  }
  std::printf("reference b%zu: %d cases, worst difference %.3g, after 0.1 s %.3g\n",
              block, cases, worst_case, worst_late);
  return 0;
}
