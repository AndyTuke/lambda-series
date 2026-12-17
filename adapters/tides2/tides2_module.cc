#include "tides2_module.h"

#include <algorithm>
#include <cmath>

#include "stmlib/dsp/dsp.h"
#include "stmlib/dsp/units.h"
#include "stmlib/utils/gate_flags.h"
#include "tides2/poly_slope_generator.h"

namespace lambda {

namespace {

// The firmware's native rate (tides2/io_buffer.h).
constexpr double kNativeRate = 62500.0;
constexpr int kNativeBlock = 8;
constexpr int kMaxChunk = 64;  // samples rendered per call to the engine

// Root frequency of each range at zero transposition, in cycles per sample
// (low 0.125 Hz, control 2 Hz, audio 130.81 Hz = C3), as in tides2/tides.cc.
constexpr float kRootHz[3] = {0.125f, 2.0f, 130.81f};

// Front-panel taper of the Shape knob (tides2/cv_reader.cc): finer control around
// the middle, where the useful shapes are.
const float kShapeBreakpoints[] = {0.0f, 0.26f, 0.34f, 0.42f, 0.5f, 0.58f, 0.66f, 0.74f, 1.0f, 1.0f};

// MIDI note that plays at zero transposition when "Track pitch" is on (C3).
constexpr float kRootNote = 48.0f;

ParamInfo continuous(const char* id, const char* name, float lo, float hi, float def,
                     bool modulatable) {
  ParamInfo p;
  p.id = id;
  p.name = name;
  p.minValue = lo;
  p.maxValue = hi;
  p.defaultValue = def;
  p.modulatable = modulatable;
  return p;
}

ParamInfo choice(const char* id, const char* name, std::vector<std::string> names, int def) {
  ParamInfo p;
  p.id = id;
  p.name = name;
  p.kind = ParamKind::Choice;
  p.minValue = 0.0f;
  p.maxValue = static_cast<float>(names.size() - 1);
  p.defaultValue = static_cast<float>(def);
  p.choices = std::move(names);
  p.modulatable = false;
  return p;
}

}  // namespace

Tides2Module::Tides2Module() {
  info_.id = "poly_slope";
  info_.name = "Poly Slope Generator";  // working title
  info_.nativeSampleRate = kNativeRate;
  info_.nativeBlockSize = kNativeBlock;
  info_.acceptsNotes = true;

  info_.params.resize(kNumParams);
  info_.params[kRange] = choice("range", "Range", {"Low", "Control", "Audio"}, 1);
  info_.params[kRampMode] = choice("ramp_mode", "Ramp mode", {"AD", "Looping", "AR"}, 1);
  info_.params[kOutputMode] =
      choice("output_mode", "Output mode", {"Gates", "Amplitude", "Slope/Phase", "Frequency"}, 2);
  info_.params[kFrequency] = continuous("frequency", "Frequency", -48, 48, 0, true);
  info_.params[kSlope] = continuous("slope", "Slope", 0, 1, 0.5f, true);
  info_.params[kShape] = continuous("shape", "Shape", 0, 1, 0.5f, true);
  info_.params[kSmoothness] = continuous("smoothness", "Smoothness", 0, 1, 0.5f, true);
  info_.params[kShift] = continuous("shift", "Shift", 0, 1, 0.5f, true);
  ParamInfo track;
  track.id = "track_pitch";
  track.name = "Track pitch";
  track.kind = ParamKind::Toggle;
  track.maxValue = 1.0f;
  track.defaultValue = 0.0f;
  track.modulatable = false;
  info_.params[kTrackPitch] = track;

  for (int i = 1; i <= kNumOutputs; ++i) {
    info_.audioPorts.push_back({"out" + std::to_string(i), "Out " + std::to_string(i), 1, false, true});
    info_.modOutputs.push_back({"out" + std::to_string(i), "Out " + std::to_string(i), true});
  }
}

Tides2Module::~Tides2Module() = default;

void Tides2Module::prepare() {
  generator_ = std::make_unique<tides::PolySlopeGenerator>();
  reset();
}

void Tides2Module::reset() {
  notes_.reset();
  previousGate_ = stmlib::GATE_FLAG_LOW;
  previousOutputMode_ = -1;
  if (!generator_) return;
  generator_->Init();

  // After Init the AD envelope is mid-cycle and would play once on its own (the
  // hardware does the same at power-up). Run it to its end, then let the engine's
  // parameter smoothing settle, so the module starts at rest.
  stmlib::GateFlags low[16] = {};
  tides::PolySlopeGenerator::OutputSample scratch[16];
  generator_->Render(tides::RAMP_MODE_AD, tides::OUTPUT_MODE_SLOPE_PHASE, tides::RANGE_CONTROL,
                     0.25f, 0.5f, 0.5f, 0.5f, 0.5f, low, nullptr, scratch, 8);
  generator_->Render(tides::RAMP_MODE_AD, tides::OUTPUT_MODE_SLOPE_PHASE, tides::RANGE_CONTROL,
                     kRootHz[1] / static_cast<float>(kNativeRate), 0.5f, 0.5f, 0.5f, 0.5f, low,
                     nullptr, scratch, 16);
  generator_->Reset();
}

void Tides2Module::process(const ProcessBlock& block) {
  const float* v = block.paramValues;
  const int rangeIndex = std::clamp(static_cast<int>(std::lround(v[kRange])), 0, 2);
  const auto rampMode = static_cast<tides::RampMode>(
      std::clamp(static_cast<int>(std::lround(v[kRampMode])), 0, 2));
  const int outputIndex = std::clamp(static_cast<int>(std::lround(v[kOutputMode])), 0, 3);
  const auto outputMode = static_cast<tides::OutputMode>(outputIndex);
  const tides::Range range = rangeIndex < 2 ? tides::RANGE_CONTROL : tides::RANGE_AUDIO;

  // Changing the output mode clears the smoothing filter, as the firmware does.
  if (outputIndex != previousOutputMode_) {
    generator_->Reset();
    previousOutputMode_ = outputIndex;
  }

  const float shape = stmlib::Interpolate(kShapeBreakpoints, v[kShape], 8.0f);
  float lastValue[kNumOutputs] = {0, 0, 0, 0};

  int nextNote = 0;
  for (int pos = 0; pos < block.numSamples;) {
    const int n = std::min(kMaxChunk, block.numSamples - pos);

    // Gate flags per sample from the held notes (a held note is the gate input).
    stmlib::GateFlags gate[kMaxChunk];
    for (int i = 0; i < n; ++i) {
      while (nextNote < block.numNotes && block.notes[nextNote].sampleOffset <= pos + i) {
        notes_.handle(block.notes[nextNote++]);
      }
      gate[i] = stmlib::ExtractGateFlags(previousGate_, notes_.gate());
      previousGate_ = gate[i];
    }

    // Frequency: the knob in semitones above the range's root, plus the played
    // note and the pitch wheel when tracking pitch.
    float semitones = v[kFrequency];
    if (v[kTrackPitch] > 0.5f) {
      semitones += notes_.note() - kRootNote + block.pitchBendSemitones;
    }
    semitones = std::clamp(semitones, -128.0f, 127.0f);
    const float frequency =
        kRootHz[rangeIndex] / static_cast<float>(kNativeRate) * stmlib::SemitonesToRatio(semitones);

    tides::PolySlopeGenerator::OutputSample out[kMaxChunk];
    generator_->Render(rampMode, outputMode, range, frequency, v[kSlope], shape, v[kSmoothness],
                       v[kShift], gate, nullptr, out, static_cast<size_t>(n));

    // Engine output is in volts (8 V full scale); the plugin output is that over 8.
    for (int c = 0; c < kNumOutputs; ++c) {
      for (int i = 0; i < n; ++i) {
        if (c < block.numAudioOut) block.audioOut[c][pos + i] = out[i].channel[c] / 8.0f;
      }
      lastValue[c] = out[n - 1].channel[c];
    }
    pos += n;
  }

  // Modulation outputs: the last value of the block as -1..1. Looping shapes are
  // bipolar (+/-5 V on the hardware); envelopes and gates are unipolar (0..8 V).
  if (block.modOutputs) {
    for (int c = 0; c < kNumOutputs; ++c) {
      const float unit = rampMode == tides::RAMP_MODE_LOOPING ? lastValue[c] / 5.0f
                                                              : lastValue[c] / 8.0f;
      block.modOutputs[c] = std::clamp(unit, -1.0f, 1.0f);
    }
  }
}

}  // namespace lambda
