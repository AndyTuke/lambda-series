// Generic JUCE processor that hosts any lambda::Module.
//
// Builds host parameters, output buses and MIDI handling from ModuleInfo, and
// runs the module through a RateBlockAdapter so it always sees its native rate
// and block size. Modulation outputs are sent as MIDI CC (7-bit for now; this is
// kept in one place, sendModOutputs(), so the transport can change).
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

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

  static constexpr int kMaxNotesPerBlock = 1024;
  static constexpr int kFirstModCc = 20;

  std::unique_ptr<Module> module_;
  RateBlockAdapter adapter_;
  juce::String name_;
  bool prepared_ = false;

  std::vector<juce::RangedAudioParameter*> params_;
  std::vector<float> paramValues_;
  std::vector<NoteEvent> notes_;
  std::vector<float> modOut_;
  std::vector<int> lastCc_;

  // One pointer per module output channel, in port order. Channels of disabled
  // buses point at a silent scratch buffer.
  std::vector<float*> channelPtrs_;
  juce::AudioBuffer<float> scratch_;
};

}  // namespace lambda
