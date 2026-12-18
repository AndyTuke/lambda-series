// λ Ebb: ramp generator, written in the subset of C++ that maps one to one onto Nitro.
//
// Port of tides2/ramp_generator.h (RampGenerator<4>) from Mutable Instruments Tides 2,
// Copyright 2017 Emilie Gillet, MIT licence (third_party/eurorack/tides2). The Nitro source is
// a near line-for-line copy of this file, so keep to what Nitro has: global state, fixed arrays,
// plain functions, f32 and i32, no pointers, no templates (the template flags become ints).
//
// Differences from upstream, all deliberate:
// - Only the control range (Low and Medium). The audio-range branch of looping mode with the
//   frequency output mode is left out, because the first version has no audio range.
// - The next ratios are copied in (rg_next_ratio, rg_next_q) instead of held as a pointer.
// - The pulse widths arrive in rg_pw, the shared input array, instead of as a pointer.
#ifndef LAMBDA_EBB_RAMP_GENERATOR_H_
#define LAMBDA_EBB_RAMP_GENERATOR_H_

namespace ebb {

// Ramp modes, output modes and gate flag bits, with the upstream values.
const int RAMP_AD = 0;
const int RAMP_LOOPING = 1;
const int RAMP_AR = 2;

const int OUT_GATES = 0;
const int OUT_AMPLITUDE = 1;
const int OUT_SLOPE_PHASE = 2;
const int OUT_FREQUENCY = 3;

const int GATE_HIGH = 1;
const int GATE_RISING = 2;

// State, one entry per output channel.
float rg_master_phase;
int rg_wrap_counter[4];
float rg_phase[4];
float rg_frequency[4];
float rg_ratio[4];
int rg_q[4];

// Inputs set by the caller before each step.
float rg_next_ratio[4];
int rg_next_q[4];
float rg_pw[4];

void rg_init() {
  rg_master_phase = 0.0f;
  for (int i = 0; i < 4; ++i) {
    rg_phase[i] = 0.0f;
    rg_frequency[i] = 0.0f;
    rg_wrap_counter[i] = 0;
    rg_ratio[i] = 1.0f;
    rg_q[i] = 1;
    rg_next_ratio[i] = 1.0f;
    rg_next_q[i] = 1;
  }
}

// Every channel with a wrap counter at its ratio's period takes its next ratio.
void rg_count_wrap(int n) {
  for (int i = 0; i < n; ++i) {
    rg_wrap_counter[i] = rg_wrap_counter[i] + 1;
    if (rg_wrap_counter[i] >= rg_q[i]) {
      rg_ratio[i] = rg_next_ratio[i];
      rg_q[i] = rg_next_q[i];
      rg_wrap_counter[i] = 0;
    }
  }
}

// One sample. use_ramp: follow an external ramp (the clock) instead of the free-running phase.
void rg_step(int ramp_mode, int output_mode, int use_ramp, float f0, int gate_flags, float ramp) {
  // Only the frequency mode, and AR in slope/phase mode, run all four channels.
  int n = 1;
  if (output_mode == OUT_FREQUENCY || (output_mode == OUT_SLOPE_PHASE && ramp_mode == RAMP_AR)) {
    n = 4;
  }

  if (ramp_mode == RAMP_AD) {
    if ((gate_flags & GATE_RISING) != 0) {
      for (int i = 0; i < n; ++i) { rg_phase[i] = 0.0f; }
    }
    for (int i = 0; i < n; ++i) {
      rg_frequency[i] = fminf(f0 * rg_next_ratio[i], 0.25f);
      if (use_ramp != 0) {
        rg_phase[i] = ramp * rg_next_ratio[i];
      } else {
        rg_phase[i] = rg_phase[i] + rg_frequency[i];
      }
      rg_phase[i] = fminf(rg_phase[i], 1.0f);
    }
  }

  if (ramp_mode == RAMP_AR) {
    if (output_mode == OUT_SLOPE_PHASE) {
      for (int i = 0; i < n; ++i) { rg_frequency[i] = f0; }
    } else {
      for (int i = 0; i < n; ++i) { rg_frequency[i] = fminf(f0 * rg_next_ratio[i], 0.25f); }
    }

    // Rise while the gate (or the first half of the clock ramp) is high, then fall.
    int ramp_up = 0;
    if (use_ramp != 0) {
      if (ramp < 0.5f) { ramp_up = 1; }
    } else {
      if ((gate_flags & GATE_HIGH) != 0) { ramp_up = 1; }
    }
    float clip_at = 1.0f;
    if (ramp_up != 0) { clip_at = 0.5f; }

    for (int i = 0; i < n; ++i) {
      if (rg_phase[i] < 0.5f && ramp_up == 0) {
        rg_phase[i] = 0.5f;
      } else if (rg_phase[i] > 0.5f && ramp_up != 0) {
        rg_phase[i] = 0.0f;
      }
      float this_pw = rg_pw[i];
      if (output_mode == OUT_FREQUENCY) { this_pw = rg_pw[0]; }
      float slope = 0.0f;
      if (rg_phase[i] < 0.5f) {
        slope = 0.5f / (1.0e-6f + this_pw);
      } else {
        slope = 0.5f / (1.0f + 1.0e-6f - this_pw);
      }
      rg_phase[i] = rg_phase[i] + rg_frequency[i] * slope;
      rg_phase[i] = fminf(rg_phase[i], clip_at);
    }
  }

  if (ramp_mode == RAMP_LOOPING) {
    if (use_ramp != 0) {
      for (int i = 0; i < n; ++i) { rg_frequency[i] = fminf(f0 * rg_ratio[i], 0.25f); }
      if (ramp < rg_master_phase) { rg_count_wrap(n); }
      rg_master_phase = ramp;
    } else {
      int reset = 0;
      if ((gate_flags & GATE_RISING) != 0) {
        rg_master_phase = 0.0f;
        for (int i = 0; i < n; ++i) {
          rg_ratio[i] = rg_next_ratio[i];
          rg_q[i] = rg_next_q[i];
          rg_wrap_counter[i] = 0;
        }
        reset = 1;
      }
      for (int i = 0; i < n; ++i) { rg_frequency[i] = fminf(f0 * rg_ratio[i], 0.25f); }
      if (reset == 0) { rg_master_phase = rg_master_phase + f0; }
      if (rg_master_phase >= 1.0f) {
        rg_master_phase = rg_master_phase - 1.0f;
        rg_count_wrap(n);
      }
    }
    // Each channel runs at its ratio of the master phase; keep the fractional part.
    for (int i = 0; i < n; ++i) {
      float mult_phase = (rg_master_phase + (float)rg_wrap_counter[i]) * rg_ratio[i];
      int whole = (int)mult_phase;
      rg_phase[i] = mult_phase - (float)whole;
    }
  }
}

}  // namespace ebb

#endif  // LAMBDA_EBB_RAMP_GENERATOR_H_
