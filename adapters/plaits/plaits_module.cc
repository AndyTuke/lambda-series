#include "plaits_module.h"

#include <algorithm>
#include <cmath>

#include "plaits/dsp/voice.h"
#include "stmlib/utils/buffer_allocator.h"

namespace lambda {

namespace {

// Upstream firmware gives the voice a 16 KB scratch buffer shared by all engines.
constexpr size_t kSharedBufferSize = 16384;

// Added to the MIDI note before it is handed to the voice. Confirmed by the
// smoke test (MIDI note 69 must come out at 440 Hz).
constexpr float kNoteOffset = 0.0f;

// Registration order in plaits::Voice::Init, which is also the engine index.
const char* const kEngineNames[] = {
    "Virtual analog VCF", "Phase distortion", "Six-op FM A", "Six-op FM B",
    "Six-op FM C",        "Wave terrain",     "String machine", "Chiptune",
    "Virtual analog",     "Waveshaping",      "FM",             "Grain",
    "Additive",           "Wavetable",        "Chord",          "Speech",
    "Swarm",              "Noise",            "Particle",       "String",
    "Modal",              "Bass drum",        "Snare drum",     "Hi-hat"};

ParamInfo continuous(const char* id, const char* name, float lo, float hi,
                     float def, bool modulatable) {
  ParamInfo p;
  p.id = id;
  p.name = name;
  p.kind = ParamKind::Continuous;
  p.minValue = lo;
  p.maxValue = hi;
  p.defaultValue = def;
  p.modulatable = modulatable;
  return p;
}

}  // namespace

PlaitsModule::PlaitsModule() {
  info_.id = "macro_osc";
  info_.name = "Macro Oscillator";  // working title
  info_.nativeSampleRate = 48000.0;
  info_.nativeBlockSize = static_cast<int>(plaits::kBlockSize);
  info_.acceptsNotes = true;

  ParamInfo engine;
  engine.id = "engine";
  engine.name = "Engine";
  engine.kind = ParamKind::Choice;
  engine.minValue = 0.0f;
  engine.maxValue = static_cast<float>(plaits::kMaxEngines - 1);
  engine.defaultValue = 8.0f;
  engine.modulatable = true;
  for (const char* n : kEngineNames) engine.choices.emplace_back(n);

  info_.params.resize(kNumParams);
  info_.params[kEngine] = engine;
  info_.params[kHarmonics] = continuous("harmonics", "Harmonics", 0, 1, 0.5f, true);
  info_.params[kTimbre] = continuous("timbre", "Timbre", 0, 1, 0.5f, true);
  info_.params[kMorph] = continuous("morph", "Morph", 0, 1, 0.5f, true);
  info_.params[kTranspose] = continuous("transpose", "Transpose", -48, 48, 0, true);
  info_.params[kFmAmount] = continuous("fm_amount", "FM amount", -1, 1, 0, false);
  info_.params[kTimbreAmount] = continuous("timbre_amount", "Timbre mod", -1, 1, 0, false);
  info_.params[kMorphAmount] = continuous("morph_amount", "Morph mod", -1, 1, 0, false);
  info_.params[kDecay] = continuous("decay", "Decay", 0, 1, 0.5f, false);
  info_.params[kLpgColour] = continuous("lpg_colour", "LPG colour", 0, 1, 0.5f, false);

  info_.audioPorts.push_back({"main", "Main", 1, false});
  info_.audioPorts.push_back({"aux", "Aux", 1, false});
}

PlaitsModule::~PlaitsModule() = default;

void PlaitsModule::prepare() {
  shared_buffer_.assign(kSharedBufferSize, 0);
  voice_ = std::make_unique<plaits::Voice>();
  reset();
}

void PlaitsModule::reset() {
  num_held_ = 0;
  gate_ = false;
  note_ = 60.0f;
  if (!voice_) return;
  std::fill(shared_buffer_.begin(), shared_buffer_.end(), 0);
  stmlib::BufferAllocator allocator(shared_buffer_.data(), shared_buffer_.size());
  voice_->Init(&allocator);
}

void PlaitsModule::handleNote(const NoteEvent& e) {
  const int key = static_cast<int>(std::lround(e.note));
  if (e.on) {
    if (num_held_ == kMaxHeldNotes) {
      std::copy(held_.begin() + 1, held_.end(), held_.begin());
      --num_held_;
    }
    held_[num_held_++] = key;
    note_ = e.note;
  } else {
    for (int i = num_held_ - 1; i >= 0; --i) {
      if (held_[i] == key) {
        std::copy(held_.begin() + i + 1, held_.begin() + num_held_, held_.begin() + i);
        --num_held_;
        break;
      }
    }
    if (num_held_ > 0) note_ = static_cast<float>(held_[num_held_ - 1]);
  }
  gate_ = num_held_ > 0;
}

void PlaitsModule::process(const ProcessBlock& block) {
  const float* v = block.paramValues;

  plaits::Patch patch{};
  patch.engine = static_cast<int>(std::lround(v[kEngine]));
  patch.harmonics = v[kHarmonics];
  patch.timbre = v[kTimbre];
  patch.morph = v[kMorph];
  patch.note = v[kTranspose];
  patch.frequency_modulation_amount = v[kFmAmount];
  patch.timbre_modulation_amount = v[kTimbreAmount];
  patch.morph_modulation_amount = v[kMorphAmount];
  patch.decay = v[kDecay];
  patch.lpg_colour = v[kLpgColour];

  const size_t chunk_size = plaits::kBlockSize;
  plaits::Voice::Frame frames[plaits::kMaxBlockSize];
  int next_note = 0;

  for (int pos = 0; pos < block.numSamples;) {
    const int n = std::min<int>(static_cast<int>(chunk_size), block.numSamples - pos);

    // Note events are applied at chunk boundaries (12 samples, 0.25 ms).
    while (next_note < block.numNotes &&
           block.notes[next_note].sampleOffset < pos + n) {
      handleNote(block.notes[next_note++]);
    }

    plaits::Modulations mod{};
    mod.note = note_ + kNoteOffset + block.pitchBendSemitones;
    mod.trigger = gate_ ? 1.0f : 0.0f;
    mod.trigger_patched = true;  // MIDI gate is the trigger input
    // Everything else is unpatched: knobs only, internal envelopes active.

    voice_->Render(patch, mod, frames, static_cast<size_t>(n));

    for (int i = 0; i < n; ++i) {
      if (block.numAudioOut > 0) block.audioOut[0][pos + i] = frames[i].out / 32768.0f;
      if (block.numAudioOut > 1) block.audioOut[1][pos + i] = frames[i].aux / 32768.0f;
    }
    pos += n;
  }
}

}  // namespace lambda
