// λ Ebb: ramp shaper and waveshaper, written in the subset of C++ that maps one to one onto Nitro.
//
// Port of tides2/ramp_shaper.h (RampShaper and RampWaveshaper) from Mutable Instruments Tides 2,
// Copyright 2017 Emilie Gillet, MIT licence (third_party/eurorack/tides2). One instance of each
// per output channel upstream; here each keeps its state in arrays indexed by channel.
//
// Differences from upstream, all deliberate:
// - Only the control range. The band-limited (polyBLEP) slope and pulse are used only by the
//   audio range, so they and the state they need (next_sample_) are left out.
// - The waveshaper reads the wavetable through a row offset (shape_row * 1025) instead of a
//   pointer; lut_wavetable is the upstream table here and the generated copy in Nitro.
#ifndef LAMBDA_EBB_RAMP_SHAPER_H_
#define LAMBDA_EBB_RAMP_SHAPER_H_

#include "tides2/resources.h"

namespace ebb {

// Ramp shaper state, per channel.
float rs_previous_phase_shift[4];

// Waveshaper state, per channel (only AR mode uses it).
float ws_previous_input[4];
float ws_previous_output[4];
float ws_breakpoint[4];

void rs_init() {
  for (int i = 0; i < 4; ++i) {
    rs_previous_phase_shift[i] = 0.0f;
    ws_previous_input[i] = 0.0f;
    ws_previous_output[i] = 0.0f;
    ws_breakpoint[i] = 0.0f;
  }
}

// A ramp that rises to 0.5 at pw and falls back from there, optionally shifted in phase.
float rs_skewed_ramp(int channel, float phase, float phase_shift, float frequency, float pw) {
  if (phase_shift != 0.0f) {
    phase = phase + phase_shift;
    frequency = frequency + (phase_shift - rs_previous_phase_shift[channel]);
    rs_previous_phase_shift[channel] = phase_shift;
    if (phase >= 1.0f) {
      phase = phase - 1.0f;
    } else if (phase < 0.0f) {
      phase = phase + 1.0f;
    }
  }
  // Keep the pulse width away from the ends, by twice the frequency.
  float low = fabsf(frequency) * 2.0f;
  float high = 1.0f - 2.0f * fabsf(frequency);
  if (pw < low) {
    pw = low;
  } else if (pw > high) {
    pw = high;
  }
  float slope_up = 0.5f / pw;
  float slope_down = 0.5f / (1.0f - pw);
  if (phase < pw) { return phase * slope_up; }
  return (phase - pw) * slope_down + 0.5f;
}

// The slope for one channel: AD skews the ramp, AR passes the phase, looping skews and shifts.
float rs_slope(int channel, int ramp_mode, float phase, float phase_shift, float frequency, float pw) {
  if (ramp_mode == 0) { return rs_skewed_ramp(channel, phase, 0.0f, frequency, pw); }
  if (ramp_mode == 2) { return phase; }
  return rs_skewed_ramp(channel, phase, phase_shift, frequency, pw);
}

// End of attack: high once the phase passes the pulse width (the half way point in AR).
float rs_eoa(int ramp_mode, float phase, float pw) {
  if (ramp_mode == 2) {
    if (phase >= 0.5f) { return 1.0f; }
    return 0.0f;
  }
  if (phase >= pw) { return 1.0f; }
  return 0.0f;
}

// End of release: a short pulse at the start of each loop, or high once the slope has ended.
float rs_eor(int ramp_mode, float phase, float frequency) {
  if (ramp_mode == 1) {
    float pw = fminf(0.5f, 96.0f * frequency);
    if (phase < pw) { return 1.0f; }
    return 0.0f;
  }
  if (phase >= 1.0f) { return 1.0f; }
  return 0.0f;
}

// The Shape waveshaper: reads two neighbouring curves of the wavetable (rows shape_row and
// shape_row + 1, 1025 entries each) at the input, and crossfades them by shape_fractional.
// In AR mode the output is rescaled from the level where the gate changed, so a release starts
// where the attack stopped.
float ws_shape(int channel, int ramp_mode, float input, int shape_row, float shape_fractional) {
  int base = shape_row * 1025;
  float ws_index = 1024.0f * input;
  int ws_index_integral = (int)ws_index;
  float ws_index_fractional = ws_index - (float)ws_index_integral;
  // Upstream quirk, kept: an input of exactly 1.0 reads entry 0.
  ws_index_integral = ws_index_integral & 1023;
  float x0 = (float)tides::lut_wavetable[base + ws_index_integral] / 32768.0f;
  float x1 = (float)tides::lut_wavetable[base + ws_index_integral + 1] / 32768.0f;
  float y0 = (float)tides::lut_wavetable[base + ws_index_integral + 1025] / 32768.0f;
  float y1 = (float)tides::lut_wavetable[base + ws_index_integral + 1026] / 32768.0f;
  float x = x0 + (x1 - x0) * ws_index_fractional;
  float y = y0 + (y1 - y0) * ws_index_fractional;
  float output = x + (y - x) * shape_fractional;

  if (ramp_mode != 2) { return output; }

  if (ws_previous_input[channel] <= 0.5f && input > 0.5f) {
    ws_breakpoint[channel] = ws_previous_output[channel];
  } else if (ws_previous_input[channel] > 0.5f && input < 0.5f) {
    ws_breakpoint[channel] = ws_previous_output[channel];
  } else if (input == 1.0f) {
    ws_breakpoint[channel] = 1.0f;
  } else if (input == 0.5f) {
    ws_breakpoint[channel] = 0.0f;
  }
  if (input <= 0.5f) {
    output = ws_breakpoint[channel] + (1.0f - ws_breakpoint[channel]) * output;
  } else {
    output = ws_breakpoint[channel] * output;
  }
  ws_previous_input[channel] = input;
  ws_previous_output[channel] = output;
  return output;
}

}  // namespace ebb

#endif  // LAMBDA_EBB_RAMP_SHAPER_H_
