#include "stages_module.h"

#include <algorithm>
#include <cmath>

#include "lambda/tempo_sync.h"
#include "stages/segment_generator.h"
#include "stmlib/dsp/hysteresis_quantizer.h"
#include "stmlib/utils/gate_flags.h"

namespace lambda {

namespace {

// The firmware's native rate and block size (stages/segment_generator.h, io_buffer.h).
constexpr double kNativeRate = 31250.0;
constexpr int kNativeBlock = 8;
constexpr int kMaxChunk = 8;  // samples handed to the engine per call, as in the firmware

enum GateSource { kGateNone = 0, kGateNote = 1, kGateHost = 2 };

// The hardware keeps one note quantiser per channel plus one per sequencer step.
constexpr int kNumQuantizers = StagesModule::kNumChannels + stages::kMaxNumSegments;

ParamInfo choice(std::string id, std::string name, std::vector<std::string> names, int def) {
  ParamInfo p;
  p.id = std::move(id);
  p.name = std::move(name);
  p.kind = ParamKind::Choice;
  p.minValue = 0.0f;
  p.maxValue = static_cast<float>(names.size() - 1);
  p.defaultValue = static_cast<float>(def);
  p.choices = std::move(names);
  p.modulatable = false;
  return p;
}

int choiceValue(float v, int maxIndex) {
  return std::clamp(static_cast<int>(std::lround(v)), 0, maxIndex);
}

}  // namespace

StagesModule::StagesModule() {
  info_.id = "segment_generator";
  info_.name = "Segment Generator";  // working title
  info_.nativeSampleRate = kNativeRate;
  info_.nativeBlockSize = kNativeBlock;
  info_.acceptsNotes = true;

  info_.params.resize(kNumParams);
  info_.params[kDivision] = choice("division", "Division", syncDivisionNames(), 5);
  for (int c = 0; c < kNumChannels; ++c) {
    const std::string n = std::to_string(c + 1);
    const std::string id = "ch" + n + "_";
    const std::string label = "Ch " + n + " ";
    info_.params[paramIndex(c, kType)] =
        choice(id + "type", label + "type", {"Ramp", "Step", "Hold", "Alt"}, 0);
    ParamInfo loop;
    loop.id = id + "loop";
    loop.name = label + "loop";
    loop.kind = ParamKind::Toggle;
    loop.defaultValue = 0.0f;
    loop.modulatable = false;
    info_.params[paramIndex(c, kLoop)] = loop;
    // The first channel starts with a note gate so a held key plays an envelope;
    // the others continue its group, as on the hardware with only one gate patched.
    info_.params[paramIndex(c, kGate)] =
        choice(id + "gate", label + "gate", {"None", "Note gate", "Host clock"}, c == 0 ? 1 : 0);
    ParamInfo level;
    level.id = id + "level";
    level.name = label + "level";
    level.defaultValue = 0.5f;
    level.modulatable = true;
    info_.params[paramIndex(c, kLevel)] = level;
    ParamInfo shape = level;
    shape.id = id + "shape";
    shape.name = label + "shape";
    info_.params[paramIndex(c, kShape)] = shape;

    info_.audioPorts.push_back({"out" + n, "Out " + n, 1, false, true});
    info_.modOutputs.push_back({"out" + n, "Out " + n, false});
  }
}

StagesModule::~StagesModule() = default;

void StagesModule::prepare() {
  quantizers_ = std::make_unique<stmlib::HysteresisQuantizer2[]>(kNumQuantizers);
  for (int i = 0; i < kNumQuantizers; ++i) quantizers_[i].Init(13, 0.03f, false);
  for (int c = 0; c < kNumChannels; ++c) {
    generators_[c] = std::make_unique<stages::SegmentGenerator>();
    generators_[c]->Init(&quantizers_[c]);
  }
  reset();
}

void StagesModule::reset() {
  notes_.reset();
  previousNoteGate_ = stmlib::GATE_FLAG_LOW;
  previousHostGate_ = stmlib::GATE_FLAG_LOW;
  freePhase_ = 0.0;
  configured_ = false;  // reconfigure, which restarts every segment
  if (!generators_[0]) return;
  for (int c = 0; c < kNumChannels; ++c) generators_[c]->Init(&quantizers_[c]);
}

// Groups channels the way the hardware does (stages/chain_state.cc): a channel with a
// gate starts a group that takes in the channels after it that have none; a channel
// without a gate and no group before it runs alone.
void StagesModule::configure(const float* v) {
  unsigned signature = 0;
  for (int c = 0; c < kNumChannels; ++c) {
    const unsigned type = static_cast<unsigned>(choiceValue(v[paramIndex(c, kType)], 3));
    const unsigned loop = v[paramIndex(c, kLoop)] > 0.5f ? 1u : 0u;
    const unsigned gate = static_cast<unsigned>(choiceValue(v[paramIndex(c, kGate)], 2));
    signature = (signature << 5) | type | (loop << 2) | (gate << 3);
  }
  if (configured_ && signature == signature_) return;
  signature_ = signature;
  configured_ = true;

  auto configurationOf = [&](int c) {
    stages::segment::Configuration cfg;
    cfg.type = static_cast<stages::segment::Type>(choiceValue(v[paramIndex(c, kType)], 3));
    cfg.loop = v[paramIndex(c, kLoop)] > 0.5f;
    return cfg;
  };
  auto gated = [&](int c) { return choiceValue(v[paramIndex(c, kGate)], 2) != kGateNone; };

  int head = -1;  // channel that started the current group
  for (int c = 0; c < kNumChannels; ++c) {
    if (gated(c)) {
      head = c;
      stages::segment::Configuration cfgs[kNumChannels];
      int count = 0;
      for (int j = c; j < kNumChannels && (j == c || !gated(j)); ++j) cfgs[count++] = configurationOf(j);
      if (count != 1) {  // Alt is only available for single segments
        for (int j = 0; j < count; ++j) {
          if (cfgs[j].type == stages::segment::TYPE_ALT) cfgs[j].type = stages::segment::TYPE_RAMP;
        }
      }
      generators_[c]->Configure(true, cfgs, count);
    } else if (head >= 0) {
      generators_[c]->ConfigureSlave(c - head);
    } else {
      generators_[c]->ConfigureSingleSegment(false, configurationOf(c));
    }
  }

  // A freshly configured envelope starts mid-way through its decay (the hardware does
  // the same at power-up). Run every generator briefly at its fastest rate with no
  // gate, so the module starts at rest. The real parameters are set right after.
  stages::SegmentGenerator::Output scratch[kMaxChunk];
  stmlib::GateFlags low[kMaxChunk] = {};
  for (int c = 0; c < kNumChannels; ++c) {
    for (int j = 0; j < stages::kMaxNumSegments; ++j) generators_[c]->set_segment_parameters(j, 0.0f, 0.5f);
  }
  for (int block = 0; block < 16; ++block) {
    for (int c = 0; c < kNumChannels; ++c) generators_[c]->Process(low, scratch, kMaxChunk);
  }
}

void StagesModule::process(const ProcessBlock& block) {
  const float* v = block.paramValues;
  configure(v);

  // Level and Shape of every channel go to the segment of its group they belong to.
  {
    int head = -1;
    for (int c = 0; c < kNumChannels; ++c) {
      const bool isGated = choiceValue(v[paramIndex(c, kGate)], 2) != kGateNone;
      const float level = v[paramIndex(c, kLevel)];
      const float shape = v[paramIndex(c, kShape)];
      if (isGated) {
        head = c;
        generators_[c]->set_segment_parameters(0, level, shape);
      } else if (head >= 0) {
        generators_[head]->set_segment_parameters(c - head, level, shape);
      } else {
        generators_[c]->set_segment_parameters(0, level, shape);
      }
    }
  }

  const Transport& tr = block.transport;
  const bool hostClock = tr.valid;
  const double beatsPerCycle = syncBeats(v[kDivision]);
  const double perSample = tr.bpm / 60.0 / kNativeRate;  // beats per native sample
  const bool usePosition = tr.playing && tr.ppqValid;

  float lastValue[kNumChannels] = {};
  int nextNote = 0;
  for (int pos = 0; pos < block.numSamples;) {
    const int n = std::min(kMaxChunk, block.numSamples - pos);

    stmlib::GateFlags noteGate[kMaxChunk];
    stmlib::GateFlags hostGate[kMaxChunk];
    static const stmlib::GateFlags kNoGate[kMaxChunk] = {};
    for (int i = 0; i < n; ++i) {
      while (nextNote < block.numNotes && block.notes[nextNote].sampleOffset <= pos + i) {
        notes_.handle(block.notes[nextNote++]);
      }
      noteGate[i] = stmlib::ExtractGateFlags(previousNoteGate_, notes_.gate());
      previousNoteGate_ = noteGate[i];

      bool high = false;
      if (hostClock) {
        double cycles;
        if (usePosition) {
          cycles = (tr.ppqStart + (pos + i) * perSample) / beatsPerCycle;
        } else {
          freePhase_ += perSample / beatsPerCycle;  // keep moving while stopped
          cycles = freePhase_;
        }
        high = (cycles - std::floor(cycles)) < 0.5;
        if (usePosition) freePhase_ = cycles - std::floor(cycles);
      }
      hostGate[i] = stmlib::ExtractGateFlags(previousHostGate_, high);
      previousHostGate_ = hostGate[i];
    }

    // Channels run in order: a continuing channel reads what its group's first
    // channel just wrote.
    stages::SegmentGenerator::Output out[kMaxChunk];
    for (int c = 0; c < kNumChannels; ++c) {
      const int source = choiceValue(v[paramIndex(c, kGate)], 2);
      const stmlib::GateFlags* gate =
          source == kGateNote ? noteGate : (source == kGateHost ? hostGate : kNoGate);
      generators_[c]->Process(gate, out, static_cast<size_t>(n));
      if (c < block.numAudioOut) {
        for (int i = 0; i < n; ++i) block.audioOut[c][pos + i] = out[i].value;
      }
      lastValue[c] = out[n - 1].value;
    }
    pos += n;
  }

  if (block.modOutputs) {
    for (int c = 0; c < kNumChannels; ++c) block.modOutputs[c] = std::clamp(lastValue[c], -1.0f, 1.0f);
  }
}

}  // namespace lambda
