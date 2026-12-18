// λ Ebb: slope generator, written in the subset of C++ that maps one to one onto Nitro.
//
// Port of tides2/poly_slope_generator.h and .cc (PolySlopeGenerator) from Mutable Instruments
// Tides 2, Copyright 2017 Emilie Gillet, MIT licence (third_party/eurorack/tides2). It ties the
// ramp generator and the shapers together and makes the four outputs for each output mode.
//
// Differences from upstream, all deliberate:
// - Only the control range (Low and Medium): is_phasor is always true, the control ratio table
//   is used, there is no equal-power panning and the phase steps are the partial ones.
// - One sample per call. Upstream renders blocks and glides each parameter across a block; with
//   one sample per call the glide is a single step, but the same arithmetic is kept
//   (state + (target - state)) so that the port matches upstream run at a block size of 1.
// - The ratio table is two flat arrays (ratio and period), 21 rows of 4.
#ifndef LAMBDA_EBB_SLOPE_GENERATOR_H_
#define LAMBDA_EBB_SLOPE_GENERATOR_H_

#include "tides2/resources.h"

#include "ramp_generator.h"
#include "ramp_shaper.h"

namespace ebb {

// The frequency mode's ratios for the control range, 21 rows of 4 channels, chosen by Shift.
// Copied from control_ratio_table_ (poly_slope_generator.cc), including the rows whose period
// does not match the ratio's denominator; Andy decides before any of those change.
const float sg_ratio_table[84] = {
  1.0f, 0.5f, 0.25f, 0.125f,
  1.0f, 0.5f, 0.33333333f, 0.2f,
  1.0f, 0.5f, 0.33333333f, 0.25f,
  1.0f, 0.66666666f, 0.5f, 0.25f,
  1.0f, 0.66666666f, 0.5f, 0.33333333f,
  1.0f, 0.75f, 0.66666666f, 0.5f,
  1.0f, 0.8f, 0.66666666f, 0.5f,
  1.0f, 0.8f, 0.75f, 0.5f,
  1.0f, 0.8f, 0.75f, 0.66666666f,
  1.0f, 0.909090909091f, 0.857142857143f, 0.8f,
  1.0f, 1.0f, 1.0f, 1.0f,
  1.0f, 1.09090909091f, 1.142857143f, 1.2f,
  1.0f, 1.25f, 1.33333333f, 1.5f,
  1.0f, 1.25f, 1.33333333f, 2.0f,
  1.0f, 1.25f, 1.5f, 2.0f,
  1.0f, 1.33333333f, 1.5f, 2.0f,
  1.0f, 1.5f, 2.0f, 3.0f,
  1.0f, 1.5f, 2.0f, 4.0f,
  1.0f, 2.0f, 3.0f, 4.0f,
  1.0f, 2.0f, 3.0f, 5.0f,
  1.0f, 2.0f, 4.0f, 8.0f,
};
const int sg_q_table[84] = {
  1, 2, 4, 8,
  1, 2, 3, 5,
  1, 2, 3, 4,
  1, 3, 2, 4,
  1, 3, 2, 3,
  1, 4, 3, 2,
  1, 5, 3, 2,
  1, 5, 3, 2,
  1, 5, 4, 3,
  1, 11, 7, 5,
  1, 1, 1, 1,
  1, 11, 7, 5,
  1, 4, 3, 2,
  1, 4, 3, 2,
  1, 4, 3, 2,
  1, 3, 2, 1,
  1, 2, 1, 1,
  1, 2, 1, 1,
  1, 1, 1, 1,
  1, 1, 1, 1,
  1, 1, 1, 1,
};

// Parameter states (the upstream glides), the ratio quantizer and the two-pole smoothing filter.
float sg_frequency;
float sg_pw;
float sg_shift;
float sg_shape;
float sg_fold;
int sg_ratio_index;
float sg_lp1[4];
float sg_lp2[4];

// Working space: each channel's pulse width (a global, as Nitro has no local arrays we rely on).
float sg_per_channel_pw[4];

// The four outputs of the last call, in the hardware's volts (looping +-5, AD and AR 0 to 8).
float sg_out[4];

void sg_reset() {
  for (int i = 0; i < 4; ++i) {
    sg_lp1[i] = 0.0f;
    sg_lp2[i] = 0.0f;
  }
}

void sg_init() {
  sg_frequency = 0.01f;
  sg_pw = 0.0f;
  sg_shift = 0.0f;
  sg_shape = 0.0f;
  sg_fold = 0.0f;
  sg_ratio_index = 0;
  rg_init();
  rs_init();
  sg_reset();
  for (int i = 0; i < 4; ++i) { sg_out[i] = 0.0f; }
}

// The ratio row for a Shift of 0 to 1: 21 steps with hysteresis (HysteresisQuantizer2, 0.05).
int sg_quantize_ratio(float value) {
  float v = value * 21.0f;
  v = v + -0.5f;
  float sign = 1.0f;
  if (v > (float)sg_ratio_index) { sign = -1.0f; }
  int q = (int)(v + sign * 0.05f + 0.5f);
  if (q < 0) {
    q = 0;
  } else if (q > 20) {
    q = 20;
  }
  sg_ratio_index = q;
  return q;
}

// How much of an effect to keep as the frequency rises, so that it does not alias (0 to 1).
float sg_tame(float f0, float harmonics, float order) {
  float f = f0 * harmonics;
  float max_f = 0.5f * (1.0f / order);
  float max_amount = 1.0f - (f - max_f) / (0.5f - max_f);
  if (max_amount < 0.0f) {
    max_amount = 0.0f;
  } else if (max_amount > 1.0f) {
    max_amount = 1.0f;
  }
  return max_amount * max_amount * max_amount;
}

// Linear interpolation into a float table of `size` steps (stmlib Interpolate).
float sg_interpolate_bipolar(float index) {
  float i = index * 1024.0f;
  int whole = (int)i;
  float fraction = i - (float)whole;
  float a = tides::lut_bipolar_fold[whole];
  float b = tides::lut_bipolar_fold[whole + 1];
  return a + (b - a) * fraction;
}

float sg_interpolate_unipolar(float index) {
  float i = index * 1024.0f;
  int whole = (int)i;
  float fraction = i - (float)whole;
  float a = tides::lut_unipolar_fold[whole];
  float b = tides::lut_unipolar_fold[whole + 1];
  return a + (b - a) * fraction;
}

// The Smoothness wavefolder, and the scaling to volts: looping is bipolar (+-5), the rest 0 to 8.
float sg_fold_out(int ramp_mode, float unipolar, float fold_amount) {
  if (ramp_mode == RAMP_LOOPING) {
    float bipolar = 2.0f * unipolar - 1.0f;
    float folded = 0.0f;
    if (fold_amount > 0.0f) {
      folded = sg_interpolate_bipolar(0.5f + bipolar * (0.03f + 0.46f * fold_amount));
    }
    return 5.0f * (bipolar + (folded - bipolar) * fold_amount);
  }
  float folded = 0.0f;
  if (fold_amount > 0.0f) {
    folded = sg_interpolate_unipolar(unipolar * fold_amount);
  }
  return 8.0f * (unipolar + (folded - unipolar) * fold_amount);
}

float sg_scale(int ramp_mode, float unipolar) {
  if (ramp_mode == RAMP_LOOPING) { return 10.0f * unipolar - 5.0f; }
  return 8.0f * unipolar;
}

// One sample of all four outputs (RenderInternal, one sample).
void sg_render_internal(int ramp_mode, int output_mode, float frequency, float pw_in,
                        float shape_in, float smoothness, float shift_in, int gate_flags,
                        int use_ramp, float ramp) {
  // The parameter glides, one step each: state + (target - state) / 1, as upstream rounds it.
  sg_frequency = sg_frequency + (frequency - sg_frequency);
  sg_pw = sg_pw + (pw_in - sg_pw);
  sg_shift = sg_shift + ((2.0f * shift_in - 1.0f) - sg_shift);
  sg_shape = sg_shape + ((shape_in * 5.9999f + 5.0f) - sg_shape);
  sg_fold = sg_fold + (fmaxf(2.0f * (smoothness - 0.5f), 0.0f) - sg_fold);

  // In the frequency mode, Shift picks the row of ratios the four channels run at.
  if (output_mode == OUT_FREQUENCY) {
    int row = sg_quantize_ratio(shift_in);
    for (int j = 0; j < 4; ++j) {
      rg_next_ratio[j] = sg_ratio_table[row * 4 + j];
      rg_next_q[j] = sg_q_table[row * 4 + j];
    }
  }

  float f0 = sg_frequency;
  float pw = sg_pw;
  float shift = sg_shift;
  float step = shift * (1.0f / 3.0f);
  float partial_step = shift * (1.0f / 4.0f);
  float fold = sg_fold;

  // Each channel's pulse width spreads away from pw as Shift moves from the centre.
  float pw_increment = pw * step;
  if (shift > 0.0f) { pw_increment = (1.0f - pw) * step; }
  for (int j = 0; j < 4; ++j) { sg_per_channel_pw[j] = pw + pw_increment * (float)j; }

  // Advance the ramps. A clock ramp replaces the gates.
  if (output_mode == OUT_SLOPE_PHASE && ramp_mode == RAMP_AR) {
    for (int j = 0; j < 4; ++j) { rg_pw[j] = sg_per_channel_pw[j]; }
  } else {
    rg_pw[0] = pw;
  }
  int gate = gate_flags;
  if (use_ramp != 0) { gate = 0; }
  rg_step(ramp_mode, output_mode, use_ramp, f0, gate, ramp);

  // Shape picks two neighbouring curves of the wavetable and a crossfade between them.
  float shape = sg_shape;
  int shape_row = (int)shape;
  float shape_fractional = shape - (float)shape_row;

  if (output_mode == OUT_GATES) {
    // Out 1 the shaped slope at the Shift level, out 2 the plain slope, outs 3 and 4 the gates.
    float phase = rg_phase[0];
    float frequency_0 = rg_frequency[0];
    float raw = rs_slope(0, ramp_mode, phase, 0.0f, frequency_0, pw);
    float slope = ws_shape(0, ramp_mode, raw, shape_row, shape_fractional);
    sg_out[0] = sg_fold_out(ramp_mode, slope, fold) * shift;
    sg_out[1] = sg_scale(ramp_mode, ws_shape(1, ramp_mode, raw, 8, 0.0f));
    sg_out[2] = rs_eoa(ramp_mode, phase, pw) * 8.0f;
    sg_out[3] = rs_eor(ramp_mode, phase, frequency_0) * 8.0f;
  } else if (output_mode == OUT_AMPLITUDE) {
    // One slope, panned across the four outputs by Shift.
    float phase = rg_phase[0];
    float frequency_0 = rg_frequency[0];
    float raw = rs_slope(0, ramp_mode, phase, 0.0f, frequency_0, pw);
    float shaped = ws_shape(0, ramp_mode, raw, shape_row, shape_fractional);
    float sign = 1.0f;
    if (shift < 0.0f) { sign = -1.0f; }
    float slope = sg_fold_out(ramp_mode, shaped, fold) * sign;
    float channel_index = fabsf(shift * 5.1f);
    for (int j = 0; j < 4; ++j) {
      float channel = (float)(j + 1);
      float gain = fmaxf(1.0f - fabsf(channel - channel_index), 0.0f);
      sg_out[j] = slope * gain * 1.0f;
    }
  } else if (output_mode == OUT_SLOPE_PHASE) {
    // Four slopes: in AD each has its own pulse width, in looping each is shifted in phase,
    // and in AR each channel runs its own ramp.
    float phase_shift = 0.0f;
    for (int j = 0; j < 4; ++j) {
      int source = 0;
      if (ramp_mode == RAMP_AR) { source = j; }
      float this_pw = pw;
      if (ramp_mode == RAMP_AD) { this_pw = sg_per_channel_pw[j]; }
      float raw = rs_slope(j, ramp_mode, rg_phase[source], phase_shift, rg_frequency[source], this_pw);
      sg_out[j] = sg_fold_out(ramp_mode, ws_shape(j, ramp_mode, raw, shape_row, shape_fractional), fold);
      phase_shift = phase_shift - partial_step;
    }
  } else {
    // Four slopes at the ratios of the chosen row.
    for (int j = 0; j < 4; ++j) {
      float raw = rs_slope(j, ramp_mode, rg_phase[j], 0.0f, rg_frequency[j], pw);
      sg_out[j] = sg_fold_out(ramp_mode, ws_shape(j, ramp_mode, raw, shape_row, shape_fractional), fold);
    }
  }
}

// One sample (Render): conditions the parameters as upstream does, renders, then applies the
// Smoothness low-pass when it is below the centre. use_ramp: follow the clock ramp.
void sg_render(int ramp_mode, int output_mode, float frequency, float pw, float shape,
               float smoothness, float shift, int gate_flags, int use_ramp, float ramp) {
  frequency = fminf(frequency, 0.25f);

  // Skew the low half of the Slope knob so that more useful attack times can be set.
  if (pw < 0.5f) {
    pw = 0.5f + 0.6f * (pw - 0.5f) / (fabsf(pw - 0.5f) + 0.1f);
  }
  // Locked to a clock in AR, raise the frequency to give trapezoid shapes.
  if (use_ramp != 0 && ramp_mode == RAMP_AR) {
    frequency = frequency * (1.0f + 2.0f * fabsf(pw - 0.5f));
  }

  // Reduce Shape and the folder as the frequency rises, so that they do not alias.
  float slope = 3.0f + fabsf(pw - 0.5f) * 5.0f;
  float shape_amount = fabsf(shape - 0.5f) * 2.0f;
  float shape_amount_attenuation = sg_tame(frequency, slope, 16.0f);
  shape = 0.5f + (shape - 0.5f) * shape_amount_attenuation;
  if (smoothness > 0.5f) {
    smoothness = 0.5f + (smoothness - 0.5f) *
        sg_tame(frequency, slope * (3.0f + shape_amount * shape_amount_attenuation * 5.0f), 12.0f);
  }

  sg_render_internal(ramp_mode, output_mode, frequency, pw, shape, smoothness, shift,
                     gate_flags, use_ramp, ramp);

  // Below the centre, Smoothness is a two-pole low-pass that follows the slope's frequency.
  if (smoothness < 0.5f) {
    float ratio = smoothness * 2.0f;
    ratio = ratio * ratio;
    ratio = ratio * ratio;
    int last_channel = 4;
    if (output_mode == OUT_GATES) { last_channel = 1; }
    for (int i = 0; i < last_channel; ++i) {
      int source = 0;
      if (output_mode == OUT_FREQUENCY) { source = i; }
      float f = rg_frequency[source] * 0.5f;
      f = f + (1.0f - f) * ratio;
      sg_lp1[i] = sg_lp1[i] + f * (sg_out[i] - sg_lp1[i]);
      sg_lp2[i] = sg_lp2[i] + f * (sg_lp1[i] - sg_lp2[i]);
      sg_out[i] = sg_lp2[i];
    }
  }
}

}  // namespace ebb

#endif  // LAMBDA_EBB_SLOPE_GENERATOR_H_
