#include "ModuleProcessor.h"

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
  bool first = true;
  for (const auto& port : info.audioPorts) {
    if (port.isInput) continue;  // audio inputs arrive with the first effect module
    // Only the first output is enabled by default; the rest are optional extra outs.
    props = props.withOutput(port.name, setFor(port.channels), first);
    first = false;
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
  lastCc_.assign(info.modOutputs.size(), -1);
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

  // MIDI -> note events.
  notes_.clear();
  if (acceptsMidi()) {
    for (const auto meta : midi) {
      const auto msg = meta.getMessage();
      if (notes_.size() >= static_cast<size_t>(kMaxNotesPerBlock)) break;
      if (msg.isNoteOn()) {
        notes_.push_back({meta.samplePosition, true, static_cast<float>(msg.getNoteNumber()),
                          msg.getFloatVelocity()});
      } else if (msg.isNoteOff()) {
        notes_.push_back({meta.samplePosition, false, static_cast<float>(msg.getNoteNumber()),
                          msg.getFloatVelocity()});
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
  block.modOutputs = modOut_.empty() ? nullptr : modOut_.data();
  adapter_.process(block);

  sendModOutputs(midi);
}

void ModuleProcessor::sendModOutputs(juce::MidiBuffer& midi) {
  // 7-bit MIDI CC, sent only when the value changes. Kept in one place so the
  // transport can be swapped for something higher resolution.
  const auto& outs = module_->info().modOutputs;
  for (size_t i = 0; i < outs.size(); ++i) {
    const float v = outs[i].bipolar ? (modOut_[i] + 1.0f) * 0.5f : modOut_[i];
    const int cc = juce::jlimit(0, 127, static_cast<int>(std::lround(v * 127.0f)));
    if (cc == lastCc_[i]) continue;
    lastCc_[i] = cc;
    midi.addEvent(juce::MidiMessage::controllerEvent(1, kFirstModCc + static_cast<int>(i), cc), 0);
  }
}

juce::AudioProcessorEditor* ModuleProcessor::createEditor() {
  return new juce::GenericAudioProcessorEditor(*this);
}

void ModuleProcessor::getStateInformation(juce::MemoryBlock& dest) {
  juce::XmlElement xml("lambda_state");
  for (auto* p : params_) xml.setAttribute(p->paramID, static_cast<double>(p->getValue()));
  copyXmlToBinary(xml, dest);
}

void ModuleProcessor::setStateInformation(const void* data, int size) {
  const auto xml = getXmlFromBinary(data, size);
  if (xml == nullptr || !xml->hasTagName("lambda_state")) return;
  for (auto* p : params_) {
    if (xml->hasAttribute(p->paramID)) {
      p->setValueNotifyingHost(static_cast<float>(xml->getDoubleAttribute(p->paramID)));
    }
  }
}

}  // namespace lambda
