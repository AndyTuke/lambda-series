// Generic JUCE processor that hosts any lambda::Module.
//
// Builds host parameters, output buses and MIDI handling from ModuleInfo, and
// runs the module through a RateBlockAdapter so it always sees its native rate
// and block size. Modulation outputs (signed, -1..1) go out as MIDI, in one of two
// ways chosen by a shell parameter: pitch bend (14-bit, bipolar, one MIDI channel per
// output) or a pair of CCs (positive part, negative part). Kept in sendModOutputs().
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include "lambda/module.h"
#include "lambda/rate_block_adapter.h"

namespace lambda {

class ModuleProcessor : public juce::AudioProcessor {
 public:
  explicit ModuleProcessor(std::unique_ptr<Module> module);
  ~ModuleProcessor() override = default;

  const juce::String getName() const override { return name_; }
  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

  bool hasEditor() const override { return true; }
  juce::AudioProcessorEditor* createEditor() override;

  bool acceptsMidi() const override { return module_->info().acceptsNotes; }
  bool producesMidi() const override { return !module_->info().modOutputs.empty(); }
  double getTailLengthSeconds() const override { return 0.0; }

  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}

  void getStateInformation(juce::MemoryBlock& dest) override;
  void setStateInformation(const void* data, int size) override;

 private:
  static BusesProperties makeBuses(const ModuleInfo& info);
  void sendModOutputs(juce::MidiBuffer& midi);
  void pushNote(int sampleOffset, bool on, int key, float velocity);
  void releaseSustained(int sampleOffset);
  void allNotesOff(int sampleOffset);

  static constexpr int kMaxNotesPerBlock = 1024;
  static constexpr int kFirstModCc = 20;
  static constexpr float kBendRangeSemitones = 2.0f;  // standard pitch wheel range

  std::unique_ptr<Module> module_;
  RateBlockAdapter adapter_;
  juce::String name_;
  bool prepared_ = false;

  std::vector<juce::RangedAudioParameter*> params_;
  std::vector<float> paramValues_;
  std::vector<NoteEvent> notes_;

  // Per MIDI key: 0 off, 1 held, 2 released while the sustain pedal is down.
  // The shell keeps this so modules only ever see plain note on and off events.
  std::array<std::uint8_t, 128> keyState_{};
  bool sustainDown_ = false;
  float pitchBend_ = 0.0f;  // semitones, held across blocks
  std::vector<float> modOut_;
  std::vector<int> lastCc_;
  std::vector<int> lastBend_;

  // Shell-level parameters (not the module's): how modulation outputs are sent.
  juce::AudioParameterChoice* modTransport_ = nullptr;
  std::vector<juce::RangedAudioParameter*> shellParams_;

  // One pointer per module output channel, in port order. Channels of disabled
  // buses point at a silent scratch buffer.
  std::vector<float*> channelPtrs_;
  juce::AudioBuffer<float> scratch_;
};

}  // namespace lambda
