#include "tides2_module.h"

#include <algorithm>
#include <cmath>

#include "lambda/tempo_sync.h"
#include "stmlib/dsp/dsp.h"
#include "stmlib/dsp/hysteresis_quantizer.h"
#include "stmlib/dsp/units.h"
#include "stmlib/utils/gate_flags.h"
#include "tides2/poly_slope_generator.h"
#include "tides2/ramp/ramp_extractor.h"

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

// Clock-ratio table used when the clock is a pulse train (tides2/tides.cc): the
// Frequency knob picks the ratio between the pulses and the cycle.
const tides::Ratio kRatios[20] = {
    {0.0625f, 16}, {0.125f, 8},  {0.1666666f, 6}, {0.25f, 4},      {0.3333333f, 3},
    {0.5f, 2},     {0.6666666f, 3}, {0.75f, 4},   {0.8f, 5},       {1.0f, 1},
    {1.0f, 1},     {1.25f, 4},   {1.3333333f, 3}, {1.5f, 2},       {2.0f, 1},
    {3.0f, 1},     {4.0f, 1},    {6.0f, 1},       {8.0f, 1},       {16.0f, 1}};
constexpr int kNoteClockPulse = 32;  // native samples a note-on clock pulse stays high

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
  info_.params[kClock] = choice("clock", "Clock", {"Free", "Host tempo", "MIDI notes"}, 0);
  info_.params[kDivision] = choice("division", "Division", syncDivisionNames(), 5);

  for (int i = 1; i <= kNumOutputs; ++i) {
    info_.audioPorts.push_back({"out" + std::to_string(i), "Out " + std::to_string(i), 1, false, true});
    info_.modOutputs.push_back({"out" + std::to_string(i), "Out " + std::to_string(i), true});
  }
}

Tides2Module::~Tides2Module() = default;

void Tides2Module::prepare() {
  generator_ = std::make_unique<tides::PolySlopeGenerator>();
  extractor_ = std::make_unique<tides::RampExtractor>();
  ratioQuantizer_ = std::make_unique<stmlib::HysteresisQuantizer2>();
  reset();
}

void Tides2Module::reset() {
  notes_.reset();
  previousGate_ = stmlib::GATE_FLAG_LOW;
  previousClock_ = stmlib::GATE_FLAG_LOW;
  clockPulseLeft_ = 0;
  previousClockSource_ = -1;
  previousOutputMode_ = -1;
  freePhase_ = 0.0;
  if (!generator_) return;
  generator_->Init();
  extractor_->Init(static_cast<float>(kNativeRate), 40.0f / static_cast<float>(kNativeRate));
  ratioQuantizer_->Init(20, 0.05f, false);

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

  const int clockSource = std::clamp(static_cast<int>(std::lround(v[kClock])), 0, 2);
  const Transport& tr = block.transport;
  const bool hostSync = clockSource == 1 && tr.valid;
  const double beatsPerCycle = syncBeats(v[kDivision]);
  // The extractor starts afresh whenever the note-on clock is switched on.
  if (clockSource == 2 && previousClockSource_ != 2) extractor_->Reset();
  previousClockSource_ = clockSource;

  int nextNote = 0;
  for (int pos = 0; pos < block.numSamples;) {
    const int n = std::min(kMaxChunk, block.numSamples - pos);

    // Gate flags per sample from the held notes (a held note is the gate input), and
    // for the note-on clock a short pulse at each note-on.
    stmlib::GateFlags gate[kMaxChunk];
    stmlib::GateFlags clock[kMaxChunk];
    for (int i = 0; i < n; ++i) {
      while (nextNote < block.numNotes && block.notes[nextNote].sampleOffset <= pos + i) {
        if (block.notes[nextNote].on) clockPulseLeft_ = kNoteClockPulse;
        notes_.handle(block.notes[nextNote++]);
      }
      gate[i] = stmlib::ExtractGateFlags(previousGate_, notes_.gate());
      previousGate_ = gate[i];
      clock[i] = stmlib::ExtractGateFlags(previousClock_, clockPulseLeft_ > 0);
      previousClock_ = clock[i];
      if (clockPulseLeft_ > 0) --clockPulseLeft_;
    }

    // Frequency: the knob in semitones above the range's root, plus the played
    // note and the pitch wheel when tracking pitch.
    float semitones = v[kFrequency];
    if (v[kTrackPitch] > 0.5f) {
      semitones += notes_.note() - kRootNote + block.pitchBendSemitones;
    }
    semitones = std::clamp(semitones, -128.0f, 127.0f);
    float frequency =
        kRootHz[rangeIndex] / static_cast<float>(kNativeRate) * stmlib::SemitonesToRatio(semitones);

    // An external ramp (0..1 per cycle) replaces the internal one: from the host beat
    // position, or extracted from the note-on clock.
    float ramp[kMaxChunk];
    const float* rampIn = nullptr;
    const stmlib::GateFlags* gateIn = gate;
    if (hostSync) {
      const double perSample = tr.bpm / 60.0 / kNativeRate;  // beats per native sample
      const bool useHostPosition = tr.playing && tr.ppqValid;
      for (int i = 0; i < n; ++i) {
        double cycles;
        if (useHostPosition) {
          cycles = (tr.ppqStart + (pos + i) * perSample) / beatsPerCycle;
        } else {
          freePhase_ += perSample / beatsPerCycle;  // keep moving while stopped
          cycles = freePhase_;
        }
        ramp[i] = static_cast<float>(cycles - std::floor(cycles));
      }
      if (useHostPosition) freePhase_ = ramp[n - 1];  // stopping continues from here
      frequency = static_cast<float>(perSample / beatsPerCycle);
      rampIn = ramp;
    } else if (clockSource == 2) {
      const tides::Ratio r = ratioQuantizer_->Lookup(kRatios, 0.5f + semitones * 0.0105f);
      frequency = extractor_->Process(range == tides::RANGE_AUDIO,
                                      range == tides::RANGE_AUDIO && rampMode == tides::RAMP_MODE_AR,
                                      r, clock, ramp, static_cast<size_t>(n));
      rampIn = ramp;
    }
    if (rampIn) {
      static const stmlib::GateFlags kNoGate[kMaxChunk] = {};
      gateIn = kNoGate;  // the clock drives the cycle; notes do not trigger
    }

    tides::PolySlopeGenerator::OutputSample out[kMaxChunk];
    generator_->Render(rampMode, outputMode, range, frequency, v[kSlope], shape, v[kSmoothness],
                       v[kShift], gateIn, rampIn, out, static_cast<size_t>(n));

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
