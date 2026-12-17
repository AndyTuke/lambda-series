// Drives ModuleProcessor the way a host would: plays a note and checks the audio,
// the default buses, the reported latency and the saved state.
#include <juce_audio_processors/juce_audio_processors.h>

#include <cmath>
#include <cstdio>
#include <memory>

#include "../../adapters/plaits/plaits_module.h"
#include "ModuleProcessor.h"

namespace {

int failures = 0;

void check(bool ok, const char* what) {
  std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) ++failures;
}

juce::RangedAudioParameter* findParam(juce::AudioProcessor& p, const juce::String& id) {
  for (auto* param : p.getParameters()) {
    if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(param))
      if (r->paramID == id) return r;
  }
  return nullptr;
}

// Sets a parameter from its plain value (the host would send the normalised one).
void setPlain(juce::AudioProcessor& p, const juce::String& id, float plain) {
  auto* r = findParam(p, id);
  r->setValueNotifyingHost(r->convertTo0to1(plain));
}

std::unique_ptr<lambda::ModuleProcessor> makeProcessor() {
  return std::make_unique<lambda::ModuleProcessor>(std::make_unique<lambda::PlaitsModule>());
}

}  // namespace

int main() {
  juce::ScopedJuceInitialiser_GUI juceInit;

  for (double rate : {44100.0, 48000.0, 96000.0}) {
    auto proc = makeProcessor();
    char label[160];

    // Default layout: the main output is on, the optional aux output is off.
    std::snprintf(label, sizeof label, "%.0f Hz: main bus on, aux bus off by default", rate);
    check(proc->getBusCount(false) == 2 && proc->getBus(false, 0)->isEnabled() &&
              !proc->getBus(false, 1)->isEnabled(),
          label);

    const int block = 512;
    proc->setPlayConfigDetails(0, proc->getTotalNumOutputChannels(), rate, block);
    proc->prepareToPlay(rate, block);

    // A pure sine from the FM engine, as in the adapter's own smoke test.
    setPlain(*proc, "engine", 10.0f);
    setPlain(*proc, "timbre", 0.0f);
    setPlain(*proc, "morph", 0.0f);
    setPlain(*proc, "decay", 1.0f);

    const int total = static_cast<int>(rate * 0.5);
    juce::AudioBuffer<float> all(1, total);
    all.clear();
    bool finite = true;

    for (int pos = 0; pos < total; pos += block) {
      const int n = std::min(block, total - pos);
      juce::AudioBuffer<float> buf(proc->getTotalNumOutputChannels(), n);
      buf.clear();
      juce::MidiBuffer midi;
      if (pos == 0) midi.addEvent(juce::MidiMessage::noteOn(1, 69, 1.0f), 0);
      proc->processBlock(buf, midi);
      for (int i = 0; i < n; ++i) {
        const float s = buf.getSample(0, i);
        if (!std::isfinite(s)) finite = false;
        all.setSample(0, pos + i, s);
      }
    }

    float peak = 0.0f;
    for (int i = 0; i < total; ++i) peak = std::max(peak, std::fabs(all.getSample(0, i)));
    const int a = static_cast<int>(rate * 0.1), z = static_cast<int>(rate * 0.4);
    int crossings = 0;
    for (int i = a + 1; i < z; ++i)
      crossings += (all.getSample(0, i - 1) < 0.0f) != (all.getSample(0, i) < 0.0f);
    const double freq = crossings / 2.0 / ((z - a) / rate);
    std::printf("-- %.0f Hz: peak %.3f, measured %.1f Hz, latency %d samples\n", rate, peak, freq,
                proc->getLatencySamples());

    std::snprintf(label, sizeof label, "%.0f Hz: output finite", rate);
    check(finite, label);
    std::snprintf(label, sizeof label, "%.0f Hz: output audible", rate);
    check(peak > 0.05f, label);
    std::snprintf(label, sizeof label, "%.0f Hz: MIDI note 69 plays at 440 Hz (+/-3%%)", rate);
    check(std::fabs(freq - 440.0) < 440.0 * 0.03, label);
    std::snprintf(label, sizeof label, "%.0f Hz: latency reported to the host", rate);
    check(proc->getLatencySamples() > 0 && proc->getLatencySamples() < 100, label);
  }

  // Saved state restores parameter values.
  {
    auto a = makeProcessor();
    setPlain(*a, "harmonics", 0.8f);
    setPlain(*a, "engine", 5.0f);
    juce::MemoryBlock state;
    a->getStateInformation(state);

    auto b = makeProcessor();
    b->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    const float h = findParam(*b, "harmonics")->convertFrom0to1(findParam(*b, "harmonics")->getValue());
    const float e = findParam(*b, "engine")->convertFrom0to1(findParam(*b, "engine")->getValue());
    std::printf("-- restored harmonics %.3f, engine %.1f\n", h, e);
    check(std::fabs(h - 0.8f) < 0.01f, "state restores a continuous parameter");
    check(std::fabs(e - 5.0f) < 0.01f, "state restores the engine choice");
  }

  // Every module parameter is a host parameter, with the module's stable id.
  {
    auto proc = makeProcessor();
    lambda::PlaitsModule ref;
    bool all = true;
    for (const auto& p : ref.info().params) all = all && findParam(*proc, p.id) != nullptr;
    check(all && proc->getParameters().size() == static_cast<int>(ref.info().params.size()),
          "every module parameter is exposed under its stable id");
  }

  return failures == 0 ? 0 : 1;
}
