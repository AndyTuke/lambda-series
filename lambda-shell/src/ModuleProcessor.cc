#include "ModuleProcessor.h"

#include "PanelEditor.h"

#include <algorithm>
#include <cmath>

namespace lambda {

namespace {

juce::AudioChannelSet setFor(int channels) {
  return channels == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
}

}  // namespace

juce::AudioProcessor::BusesProperties ModuleProcessor::makeBuses(const ModuleInfo& info) {
  BusesProperties props;
  for (const auto& port : info.audioPorts) {
    if (port.isInput) continue;  // audio inputs arrive with the first effect module
    props = props.withOutput(port.name, setFor(port.channels), port.defaultEnabled);
  }
  return props;
}

ModuleProcessor::ModuleProcessor(std::unique_ptr<Module> module)
    : juce::AudioProcessor(makeBuses(module->info())),
      module_(std::move(module)),
      adapter_(*module_),
      name_(module_->info().name) {
  const ModuleInfo& info = module_->info();

  for (const auto& p : info.params) {
    const juce::ParameterID id{p.id, 1};
    juce::RangedAudioParameter* param = nullptr;
    switch (p.kind) {
      case ParamKind::Continuous:
        param = new juce::AudioParameterFloat(
            id, p.name, juce::NormalisableRange<float>(p.minValue, p.maxValue), p.defaultValue);
        break;
      case ParamKind::Choice: {
        juce::StringArray choices;
        for (const auto& c : p.choices) choices.add(c);
        param = new juce::AudioParameterChoice(id, p.name, choices,
                                               static_cast<int>(p.defaultValue));
        break;
      }
      case ParamKind::Toggle:
        param = new juce::AudioParameterBool(id, p.name, p.defaultValue > 0.5f);
        break;
    }
    addParameter(param);  // the processor owns it
    params_.push_back(param);
  }

  paramValues_.assign(params_.size(), 0.0f);
  notes_.reserve(kMaxNotesPerBlock);
  modOut_.assign(info.modOutputs.size(), 0.0f);
  lastCc_.assign(info.modOutputs.size() * 2, -1);
  lastBend_.assign(info.modOutputs.size(), -1);

  if (!info.modOutputs.empty()) {
    modTransport_ = new juce::AudioParameterChoice(
        juce::ParameterID{"mod_transport", 1}, "Mod output",
        juce::StringArray{"Pitch bend (MIDI channel per output)", "CC pair (positive, negative)"}, 0);
    addParameter(modTransport_);
    shellParams_.push_back(modTransport_);
  }
}

bool ModuleProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
  // Each output bus must match its port: mono for mono ports, stereo for stereo.
  const auto& ports = module_->info().audioPorts;
  int bus = 0;
  for (const auto& port : ports) {
    if (port.isInput) continue;
    if (layouts.getChannelSet(false, bus) != setFor(port.channels) &&
        !layouts.getChannelSet(false, bus).isDisabled())
      return false;
    ++bus;
  }
  return layouts.inputBuses.isEmpty();
}

void ModuleProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
  if (!prepared_) {
    module_->prepare();
    prepared_ = true;
  }
  adapter_.prepare(sampleRate);
  setLatencySamples(adapter_.latencySamples());

  int totalChannels = 0;
  for (const auto& port : module_->info().audioPorts)
    if (!port.isInput) totalChannels += port.channels;
  channelPtrs_.assign(static_cast<size_t>(totalChannels), nullptr);
  scratch_.setSize(1, std::max(samplesPerBlock, 1));
  scratch_.clear();
  std::fill(lastCc_.begin(), lastCc_.end(), -1);
  std::fill(lastBend_.begin(), lastBend_.end(), -1);
  keyState_.fill(0);
  sustainDown_ = false;
  pitchBend_ = 0.0f;
}

void ModuleProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals noDenormals;
  const int numSamples = buffer.getNumSamples();

  if (numSamples > scratch_.getNumSamples()) {  // host exceeded its own block size
    buffer.clear();
    return;
  }

  // Host parameters -> plain values (these already include host modulation).
  for (size_t i = 0; i < params_.size(); ++i) {
    paramValues_[i] = params_[i]->convertFrom0to1(params_[i]->getValue());
  }

  // MIDI -> note events. The shell resolves sustain, all-notes-off and the pitch
  // wheel so modules only see note on, note off and a bend value.
  notes_.clear();
  if (acceptsMidi()) {
    for (const auto meta : midi) {
      const auto msg = meta.getMessage();
      const int pos = meta.samplePosition;
      if (msg.isNoteOn()) {
        const int key = msg.getNoteNumber();
        keyState_[static_cast<size_t>(key)] = 1;
        pushNote(pos, true, key, msg.getFloatVelocity());
      } else if (msg.isNoteOff()) {
        const int key = msg.getNoteNumber();
        if (keyState_[static_cast<size_t>(key)] == 0) continue;
        if (sustainDown_) {
          keyState_[static_cast<size_t>(key)] = 2;
        } else {
          keyState_[static_cast<size_t>(key)] = 0;
          pushNote(pos, false, key, msg.getFloatVelocity());
        }
      } else if (msg.isSustainPedalOn()) {
        sustainDown_ = true;
      } else if (msg.isSustainPedalOff()) {
        sustainDown_ = false;
        releaseSustained(pos);
      } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) {
        allNotesOff(pos);
      } else if (msg.isPitchWheel()) {
        pitchBend_ = (static_cast<float>(msg.getPitchWheelValue()) - 8192.0f) / 8192.0f *
                     kBendRangeSemitones;
      }
    }
  }
  midi.clear();  // anything we send back is the modulation outputs only

  // Map module output channels to host buffers (silent scratch for disabled buses).
  scratch_.clear();
  size_t ch = 0;
  int bus = 0;
  for (const auto& port : module_->info().audioPorts) {
    if (port.isInput) continue;
    juce::AudioBuffer<float> busBuffer = getBusBuffer(buffer, false, bus);
    const bool enabled = getBus(false, bus)->isEnabled();
    for (int c = 0; c < port.channels; ++c) {
      channelPtrs_[ch++] = enabled ? busBuffer.getWritePointer(c) : scratch_.getWritePointer(0);
    }
    ++bus;
  }

  ProcessBlock block;
  block.audioOut = channelPtrs_.data();
  block.numAudioOut = static_cast<int>(channelPtrs_.size());
  block.numSamples = numSamples;
  block.paramValues = paramValues_.data();
  block.notes = notes_.data();
  block.numNotes = static_cast<int>(notes_.size());
  block.pitchBendSemitones = pitchBend_;

  // Host tempo and beat position, for modules that sync.
  if (auto* playHead = getPlayHead()) {
    if (const auto position = playHead->getPosition()) {
      if (const auto bpm = position->getBpm()) {
        block.transport.valid = true;
        block.transport.bpm = *bpm;
      }
      if (const auto ppq = position->getPpqPosition()) {
        block.transport.ppqValid = true;
        block.transport.ppqStart = *ppq;
      }
      block.transport.playing = position->getIsPlaying();
    }
  }
  block.modOutputs = modOut_.empty() ? nullptr : modOut_.data();
  adapter_.process(block);

  sendModOutputs(midi);
}

void ModuleProcessor::pushNote(int sampleOffset, bool on, int key, float velocity) {
  if (notes_.size() >= static_cast<size_t>(kMaxNotesPerBlock)) return;  // never allocate
  notes_.push_back({sampleOffset, on, static_cast<float>(key), velocity});
}

// Sustain pedal up: end every note that was released while it was down.
void ModuleProcessor::releaseSustained(int sampleOffset) {
  for (int key = 0; key < 128; ++key) {
    if (keyState_[static_cast<size_t>(key)] != 2) continue;
    keyState_[static_cast<size_t>(key)] = 0;
    pushNote(sampleOffset, false, key, 0.0f);
  }
}

// All notes off / all sound off: end every note that is held or sustained.
void ModuleProcessor::allNotesOff(int sampleOffset) {
  for (int key = 0; key < 128; ++key) {
    if (keyState_[static_cast<size_t>(key)] == 0) continue;
    keyState_[static_cast<size_t>(key)] = 0;
    pushNote(sampleOffset, false, key, 0.0f);
  }
}

void ModuleProcessor::sendModOutputs(juce::MidiBuffer& midi) {
  // Signed values (-1..1), sent only when they change. A CC carries 0..127 only, so
  // pitch bend is the default: it is bipolar and 14-bit, and each output gets its own
  // MIDI channel (output n on channel n + 1) so one mapping per target is enough. The
  // alternative is two CCs per output (positive part on CC 20 + 2n, negative part on
  // CC 21 + 2n), mapped to the same target with opposite signs. Kept in one place so
  // the transport can be swapped.
  const size_t numOutputs = module_->info().modOutputs.size();
  const bool pitchBend = modTransport_ == nullptr || modTransport_->getIndex() == 0;
  for (size_t i = 0; i < numOutputs; ++i) {
    const float v = juce::jlimit(-1.0f, 1.0f, modOut_[i]);
    if (pitchBend) {
      const int value = juce::jlimit(0, 16383, 8192 + static_cast<int>(std::lround(v * 8191.0f)));
      if (value == lastBend_[i]) continue;
      lastBend_[i] = value;
      midi.addEvent(juce::MidiMessage::pitchWheel(1 + static_cast<int>(i % 16), value), 0);
      continue;
    }
    const int pair[2] = {juce::jlimit(0, 127, static_cast<int>(std::lround(std::max(v, 0.0f) * 127.0f))),
                         juce::jlimit(0, 127, static_cast<int>(std::lround(std::max(-v, 0.0f) * 127.0f)))};
    for (size_t half = 0; half < 2; ++half) {
      int& last = lastCc_[2 * i + half];
      if (pair[half] == last) continue;
      last = pair[half];
      midi.addEvent(juce::MidiMessage::controllerEvent(
                        1, kFirstModCc + static_cast<int>(2 * i + half), pair[half]), 0);
    }
  }
}

juce::AudioProcessorEditor* ModuleProcessor::createEditor() {
  if (const PanelLayout* layout = module_->panelLayout()) return new PanelEditor(*this, *layout);
  return new juce::GenericAudioProcessorEditor(*this);
}

void ModuleProcessor::getStateInformation(juce::MemoryBlock& dest) {
  juce::XmlElement xml("lambda_state");
  for (auto* p : params_) xml.setAttribute(p->paramID, static_cast<double>(p->getValue()));
  for (auto* p : shellParams_) xml.setAttribute(p->paramID, static_cast<double>(p->getValue()));
  copyXmlToBinary(xml, dest);
}

void ModuleProcessor::setStateInformation(const void* data, int size) {
  const auto xml = getXmlFromBinary(data, size);
  if (xml == nullptr || !xml->hasTagName("lambda_state")) return;
  auto restore = [&](juce::RangedAudioParameter* p) {
    if (xml->hasAttribute(p->paramID)) {
      p->setValueNotifyingHost(static_cast<float>(xml->getDoubleAttribute(p->paramID)));
    }
  };
  for (auto* p : params_) restore(p);
  for (auto* p : shellParams_) restore(p);
}

}  // namespace lambda
