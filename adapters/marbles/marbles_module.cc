#include "marbles_module.h"

#include <algorithm>
#include <cmath>

#include "lambda/tempo_sync.h"
#include "marbles/random/random_generator.h"
#include "marbles/random/random_stream.h"
#include "marbles/random/t_generator.h"
#include "marbles/random/x_y_generator.h"
#include "scales.h"
#include "stmlib/utils/gate_flags.h"

namespace lambda {

namespace {

// The firmware's native rate and block size (marbles.cc, io_buffer.h).
constexpr double kNativeRate = 32000.0;
constexpr int kNativeBlock = 5;
constexpr int kMaxChunk = 5;  // samples rendered per call to the engine, as in the firmware
constexpr int kNoteClockPulse = 32;  // native samples a note-on clock pulse stays high

enum ClockSource { kFree = 0, kHostTempo = 1, kMidiNotes = 2 };
enum DejaVuMode { kDejaVuOff = 0, kDejaVuOn = 1, kDejaVuLocked = 2 };

// Number of steps the Deja vu length knob selects (marbles.cc, loop_length).
const int kLoopLength[] = {
    1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  3,  3,  3,  3,  3,  3, 3,  3,  3,  3,  3,
    4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  5,  5,  5,  5,  6,  6, 6,  6,  6,  6,  6,
    6,  6,  6,  6,  6,  7,  7,  8,  8,  8,  8,  8,  8,  8,  8,  8,  10, 10, 10, 12, 12, 12, 12,
    12, 12, 12, 14, 14, 16};
constexpr int kNumLoopLengths = sizeof(kLoopLength) / sizeof(int);

// The Y output's divider ratios (marbles.cc, y_divider_ratios): 1/64 up to 1/1.
const marbles::Ratio kYRatios[12] = {{1, 64}, {1, 48}, {1, 32}, {1, 24}, {1, 16}, {1, 12},
                                     {1, 8},  {1, 6},  {1, 4},  {1, 3},  {1, 2},  {1, 1}};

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

int pick(float v, int maxIndex) {
  return std::clamp(static_cast<int>(std::lround(v)), 0, maxIndex);
}

// The Deja vu knob has a flat spot at 12 o'clock, which locks the loop (marbles.cc).
float dejaVuKnob(float d) {
  if (d < 0.47f) return d * 1.06382978723f;
  if (d > 0.53f) return 0.5f + (d - 0.53f) * 1.06382978723f;
  return 0.5f;
}

float dejaVuAmount(int mode, float knob) {
  return mode == kDejaVuLocked ? 0.5f : (mode == kDejaVuOn ? knob : 0.0f);
}

}  // namespace

MarblesModule::MarblesModule() {
  info_.id = "random_sampler";
  info_.name = "Random Sampler";  // working title
  info_.nativeSampleRate = kNativeRate;
  info_.nativeBlockSize = kNativeBlock;
  info_.acceptsNotes = true;  // note-ons can be the clock

  const std::vector<std::string> dejaVu = {"Off", "On", "Locked"};
  const std::vector<std::string> ranges = {"Narrow (0-2 V)", "Positive (0-5 V)", "Full (+/-5 V)"};

  info_.params.resize(kNumParams);
  info_.params[kClock] = choice("clock", "Clock", {"Free", "Host tempo", "MIDI notes"}, 0);
  info_.params[kDivision] = choice("division", "Division", syncDivisionNames(), 5);
  info_.params[kXyClock] = choice("xy_clock", "X/Y clock", {"T1+T2+T3", "T1", "T2", "T3"}, 0);
  info_.params[kTModel] = choice(
      "t_model", "T model",
      {"Complementary Bernoulli", "Clusters", "Drums", "Independent Bernoulli", "Divider",
       "Three states"},
      0);
  info_.params[kTRange] = choice("t_range", "T range", {"0.25x", "1x", "4x"}, 1);
  info_.params[kRate] = continuous("rate", "Rate", -60.0f, 60.0f, 0.0f, true);
  info_.params[kTBias] = continuous("t_bias", "T bias", 0, 1, 0.5f, true);
  info_.params[kJitter] = continuous("jitter", "Jitter", 0, 1, 0.0f, true);
  info_.params[kTDejaVu] = choice("t_deja_vu", "T Deja vu", dejaVu, kDejaVuOn);
  info_.params[kPulseWidth] = continuous("pulse_width", "Pulse width", 0, 1, 0.5f, false);
  info_.params[kPulseWidthSpread] =
      continuous("pulse_width_spread", "Pulse width spread", 0, 1, 0.0f, false);
  info_.params[kDejaVu] = continuous("deja_vu", "Deja vu", 0, 1, 0.0f, true);
  info_.params[kLength] = continuous("length", "Length", 0, 1, 0.5f, true);
  info_.params[kXControl] = choice("x_control", "X control", {"Identical", "Bump", "Tilt"}, 0);
  info_.params[kXRange] = choice("x_range", "X range", ranges, 2);
  info_.params[kXScale] =
      choice("x_scale", "X scale",
             {"Major", "Minor", "Pentatonic", "Pelog", "Raag Bhairav", "Raag Shri"}, 0);
  info_.params[kXSpread] = continuous("x_spread", "X spread", 0, 1, 0.5f, true);
  info_.params[kXBias] = continuous("x_bias", "X bias", 0, 1, 0.5f, true);
  info_.params[kXSteps] = continuous("x_steps", "X steps", 0, 1, 0.5f, true);
  info_.params[kXDejaVu] = choice("x_deja_vu", "X Deja vu", dejaVu, kDejaVuOn);
  info_.params[kYSpread] = continuous("y_spread", "Y spread", 0, 1, 0.5f, true);
  info_.params[kYBias] = continuous("y_bias", "Y bias", 0, 1, 0.5f, true);
  info_.params[kYSteps] = continuous("y_steps", "Y steps", 0, 1, 0.0f, true);
  info_.params[kYDivider] = continuous("y_divider", "Y divider", 0, 1, 0.5f, true);
  info_.params[kYRange] = choice("y_range", "Y range", ranges, 2);

  const char* names[kNumOutputs] = {"T1", "T2", "T3", "X1", "X2", "X3", "Y"};
  for (int i = 0; i < kNumOutputs; ++i) {
    const std::string id = std::string("out") + std::to_string(i + 1);
    info_.audioPorts.push_back({id, names[i], 1, false, true});
    info_.modOutputs.push_back({id, names[i], i >= 3});
  }
}

MarblesModule::~MarblesModule() = default;

void MarblesModule::prepare() {
  randomGenerator_ = std::make_unique<marbles::RandomGenerator>();
  randomStream_ = std::make_unique<marbles::RandomStream>();
  tGenerator_ = std::make_unique<marbles::TGenerator>();
  xyGenerator_ = std::make_unique<marbles::XYGenerator>();
  reset();
}

void MarblesModule::reset() {
  previousClock_ = stmlib::GATE_FLAG_LOW;
  clockPulseLeft_ = 0;
  freePhase_ = 0.0;
  if (!randomGenerator_) return;
  randomGenerator_->Init(1);
  randomStream_->Init(randomGenerator_.get());
  tGenerator_->Init(randomStream_.get(), static_cast<float>(kNativeRate));
  xyGenerator_->Init(randomStream_.get(), static_cast<float>(kNativeRate));
  for (int i = 0; i < kNumScales; ++i) xyGenerator_->LoadScale(i, kPresetScales[i]);
}

void MarblesModule::process(const ProcessBlock& block) {
  const float* v = block.paramValues;

  const int clockSource = pick(v[kClock], 2);
  const Transport& tr = block.transport;
  const bool hostSync = clockSource == kHostTempo && tr.valid;
  const bool useExternal = hostSync || clockSource == kMidiNotes;
  const double beatsPerCycle = syncBeats(v[kDivision]);
  const double perSample = tr.bpm / 60.0 / kNativeRate;  // beats per native sample
  const bool useHostPosition = tr.playing && tr.ppqValid;

  const float dejaVu = dejaVuKnob(v[kDejaVu]);
  const int length =
      kLoopLength[std::clamp(static_cast<int>(v[kLength] * kNumLoopLengths), 0, kNumLoopLengths - 1)];

  tGenerator_->set_model(static_cast<marbles::TGeneratorModel>(pick(v[kTModel], 5)));
  tGenerator_->set_range(static_cast<marbles::TGeneratorRange>(pick(v[kTRange], 2)));
  tGenerator_->set_rate(v[kRate]);
  tGenerator_->set_bias(v[kTBias]);
  tGenerator_->set_jitter(v[kJitter]);
  tGenerator_->set_deja_vu(dejaVuAmount(pick(v[kTDejaVu], 2), dejaVu));
  tGenerator_->set_length(length);
  tGenerator_->set_pulse_width_mean(v[kPulseWidth]);
  tGenerator_->set_pulse_width_std(v[kPulseWidthSpread]);

  marbles::GroupSettings x, y;
  x.control_mode = static_cast<marbles::ControlMode>(pick(v[kXControl], 2));
  x.voltage_range = static_cast<marbles::VoltageRange>(pick(v[kXRange], 2));
  x.register_mode = false;
  x.register_value = 0.5f;
  x.spread = v[kXSpread];
  x.bias = v[kXBias];
  x.steps = v[kXSteps];
  x.deja_vu = dejaVuAmount(pick(v[kXDejaVu], 2), dejaVu);
  x.length = length;
  x.ratio.p = 1;
  x.ratio.q = 1;
  x.scale_index = pick(v[kXScale], kNumScales - 1);

  y.control_mode = marbles::CONTROL_MODE_IDENTICAL;
  y.voltage_range = static_cast<marbles::VoltageRange>(pick(v[kYRange], 2));
  y.register_mode = false;
  y.register_value = 0.0f;
  y.spread = v[kYSpread];
  y.bias = v[kYBias];
  y.steps = v[kYSteps];
  y.deja_vu = 0.0f;
  y.length = 1;
  y.ratio = kYRatios[std::clamp(static_cast<int>(v[kYDivider] * 12.0f), 0, 11)];
  y.scale_index = x.scale_index;

  const auto xyClock =
      static_cast<marbles::ClockSource>(marbles::CLOCK_SOURCE_INTERNAL_T1_T2_T3 + pick(v[kXyClock], 3));

  float last[kNumOutputs] = {};
  int nextNote = 0;
  for (int pos = 0; pos < block.numSamples;) {
    const int n = std::min(kMaxChunk, block.numSamples - pos);

    // The external clock: a short pulse per note-on, or a train locked to the host.
    stmlib::GateFlags clock[kMaxChunk] = {};
    for (int i = 0; i < n; ++i) {
      while (nextNote < block.numNotes && block.notes[nextNote].sampleOffset <= pos + i) {
        if (block.notes[nextNote].on) clockPulseLeft_ = kNoteClockPulse;
        ++nextNote;
      }
      bool high = false;
      if (hostSync) {
        double cycles;
        if (useHostPosition) {
          cycles = (tr.ppqStart + (pos + i) * perSample) / beatsPerCycle;
        } else {
          freePhase_ += perSample / beatsPerCycle;  // keep moving while stopped
          cycles = freePhase_;
        }
        high = (cycles - std::floor(cycles)) < 0.5;
        if (useHostPosition) freePhase_ = cycles - std::floor(cycles);
      } else if (clockSource == kMidiNotes) {
        high = clockPulseLeft_ > 0;
        if (clockPulseLeft_ > 0) --clockPulseLeft_;
      }
      clock[i] = stmlib::ExtractGateFlags(previousClock_, high);
      previousClock_ = clock[i];
    }

    float rampBuffer[kMaxChunk * 4];
    marbles::Ramps ramps;
    ramps.master = &rampBuffer[0];
    ramps.external = &rampBuffer[kMaxChunk];
    ramps.slave[0] = &rampBuffer[kMaxChunk * 2];
    ramps.slave[1] = &rampBuffer[kMaxChunk * 3];
    bool gates[kMaxChunk * 2];
    float voltages[kMaxChunk * 4];
    bool reset = false;

    tGenerator_->Process(useExternal, &reset, clock, ramps, gates, static_cast<size_t>(n));
    xyGenerator_->Process(xyClock, x, y, &reset, clock, ramps, voltages, static_cast<size_t>(n));

    for (int i = 0; i < n; ++i) {
      const float out[kNumOutputs] = {
          gates[i * 2] ? 1.0f : 0.0f,
          ramps.master[i] < 0.5f ? 1.0f : 0.0f,
          gates[i * 2 + 1] ? 1.0f : 0.0f,
          voltages[i * 4] / 5.0f,
          voltages[i * 4 + 1] / 5.0f,
          voltages[i * 4 + 2] / 5.0f,
          voltages[i * 4 + 3] / 5.0f};
      for (int c = 0; c < kNumOutputs; ++c) {
        if (c < block.numAudioOut) block.audioOut[c][pos + i] = out[c];
        last[c] = out[c];
      }
    }
    pos += n;
  }

  if (block.modOutputs) {
    for (int c = 0; c < kNumOutputs; ++c) block.modOutputs[c] = std::clamp(last[c], -1.0f, 1.0f);
  }
}

}  // namespace lambda
