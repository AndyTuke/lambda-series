// Drives ModuleProcessor the way a host would: plays a note and checks the audio,
// the default buses, the reported latency and the saved state.
#include <juce_audio_processors/juce_audio_processors.h>

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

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

// A play head reporting a fixed tempo and beat position, for the transport test.
class FixedPlayHead : public juce::AudioPlayHead {
 public:
  juce::Optional<PositionInfo> getPosition() const override {
    PositionInfo info;
    info.setBpm(120.0);
    info.setPpqPosition(8.0);
    info.setIsPlaying(true);
    return info;
  }
};

// A silent module that records the note events it is given, for checking what the shell sends.
class RecorderModule : public lambda::Module {
 public:
  RecorderModule() {
    info_.id = "recorder";
    info_.name = "Recorder";
    info_.acceptsNotes = true;
    info_.audioPorts.push_back({"main", "Main", 1, false});
    info_.modOutputs.push_back({"mod", "Mod", true});
  }
  const lambda::ModuleInfo& info() const override { return info_; }
  void prepare() override {}
  void reset() override {}
  void process(const lambda::ProcessBlock& b) override {
    if (b.modOutputs) b.modOutputs[0] = modValue;
    if (b.transport.valid && !sawTransport) {
      sawTransport = true;
      firstBpm = b.transport.bpm;
      firstPpq = b.transport.ppqStart;
      firstPlaying = b.transport.playing;
    }
    for (int i = 0; i < b.numNotes; ++i) {
      if (!log.empty()) log += ' ';
      log += (b.notes[i].on ? '+' : '-') + std::to_string(static_cast<int>(b.notes[i].note));
    }
    for (int c = 0; c < b.numAudioOut; ++c)
      for (int i = 0; i < b.numSamples; ++i) b.audioOut[c][i] = 0.0f;
  }
  std::string log;
  float modValue = 0.0f;
  bool sawTransport = false, firstPlaying = false;
  double firstBpm = 0.0, firstPpq = 0.0;

 private:
  lambda::ModuleInfo info_;
};

std::unique_ptr<lambda::ModuleProcessor> makeProcessor() {
  return std::make_unique<lambda::ModuleProcessor>(std::make_unique<lambda::PlaitsModule>());
}

struct TimedMidi {
  double seconds;
  juce::MidiMessage msg;
};

// Renders mono audio for `seconds` with the FM sine setup, feeding MIDI at the given times.
std::vector<float> renderMidi(double rate, double seconds, const std::vector<TimedMidi>& events,
                              float decay) {
  auto proc = makeProcessor();
  const int block = 256;
  proc->setPlayConfigDetails(0, proc->getTotalNumOutputChannels(), rate, block);
  proc->prepareToPlay(rate, block);
  setPlain(*proc, "engine", 10.0f);
  setPlain(*proc, "timbre", 0.0f);
  setPlain(*proc, "morph", 0.0f);
  setPlain(*proc, "decay", decay);

  const int total = static_cast<int>(rate * seconds);
  std::vector<float> out(static_cast<size_t>(total), 0.0f);
  for (int pos = 0; pos < total; pos += block) {
    const int n = std::min(block, total - pos);
    juce::AudioBuffer<float> buf(proc->getTotalNumOutputChannels(), n);
    buf.clear();
    juce::MidiBuffer midi;
    for (const auto& e : events) {
      const int at = static_cast<int>(e.seconds * rate);
      if (at >= pos && at < pos + n) midi.addEvent(e.msg, at - pos);
    }
    proc->processBlock(buf, midi);
    for (int i = 0; i < n; ++i) out[static_cast<size_t>(pos + i)] = buf.getSample(0, i);
  }
  return out;
}

double rms(const std::vector<float>& x, double rate, double from, double to) {
  const int a = static_cast<int>(rate * from), z = static_cast<int>(rate * to);
  double sum = 0.0;
  for (int i = a; i < z; ++i) sum += static_cast<double>(x[static_cast<size_t>(i)]) * x[static_cast<size_t>(i)];
  return std::sqrt(sum / (z - a));
}

double zeroCrossFreq(const std::vector<float>& x, double rate, double from, double to) {
  const int a = static_cast<int>(rate * from), z = static_cast<int>(rate * to);
  int crossings = 0;
  for (int i = a + 1; i < z; ++i)
    crossings += (x[static_cast<size_t>(i - 1)] < 0.0f) != (x[static_cast<size_t>(i)] < 0.0f);
  return crossings / 2.0 / ((z - a) / rate);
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

  // Sustain pedal and all-notes-off, resolved by the shell. Plaits ignores note-off
  // (it is trigger-based), so a recording module shows what the shell actually sends.
  {
    using juce::MidiMessage;
    const auto on = MidiMessage::noteOn(1, 60, 1.0f);
    const auto off = MidiMessage::noteOff(1, 60);
    const auto pedalDown = MidiMessage::controllerEvent(1, 64, 127);
    const auto pedalUp = MidiMessage::controllerEvent(1, 64, 0);

    // What the module saw, as a string like "+60 -60" (+ note on, - note off).
    auto run = [](const std::vector<TimedMidi>& events) {
      auto rec = std::make_unique<RecorderModule>();
      RecorderModule* module = rec.get();
      lambda::ModuleProcessor proc(std::move(rec));
      const double rate = 48000.0;
      const int block = 256;
      proc.setPlayConfigDetails(0, proc.getTotalNumOutputChannels(), rate, block);
      proc.prepareToPlay(rate, block);
      const int total = static_cast<int>(rate * 1.0);
      for (int pos = 0; pos < total; pos += block) {
        juce::AudioBuffer<float> buf(proc.getTotalNumOutputChannels(), block);
        buf.clear();
        juce::MidiBuffer midi;
        for (const auto& e : events) {
          const int at = static_cast<int>(e.seconds * rate);
          if (at >= pos && at < pos + block) midi.addEvent(e.msg, at - pos);
        }
        proc.processBlock(buf, midi);
      }
      return module->log;
    };

    check(run({{0.1, on}, {0.2, off}}) == "+60 -60", "note on then note off reach the module");
    check(run({{0.0, pedalDown}, {0.1, on}, {0.2, off}}) == "+60",
          "sustain pedal holds a released note (no note-off yet)");
    check(run({{0.0, pedalDown}, {0.1, on}, {0.2, off}, {0.4, pedalUp}}) == "+60 -60",
          "releasing the pedal sends the held note-off");
    check(run({{0.1, on}, {0.3, MidiMessage::allNotesOff(1)}}) == "+60 -60",
          "all-notes-off ends a held note");
    check(run({{0.0, pedalDown}, {0.1, on}, {0.2, off}, {0.3, MidiMessage::allNotesOff(1)}}) ==
              "+60 -60",
          "all-notes-off ends a sustained note");
    check(run({{0.1, on}, {0.2, off}, {0.3, off}}) == "+60 -60",
          "a repeated note-off is ignored");

    // Pitch wheel at maximum (+2 semitones) raises 440 Hz to about 494 Hz.
    const auto bent = renderMidi(48000.0, 0.6,
        {{0.0, MidiMessage::noteOn(1, 69, 1.0f)}, {0.0, MidiMessage::pitchWheel(1, 16383)}}, 1.0f);
    const double f = zeroCrossFreq(bent, 48000.0, 0.1, 0.5);
    std::printf("-- pitch wheel up: %.1f Hz (expected 493.9)\n", f);
    check(std::fabs(f - 493.9) < 493.9 * 0.03, "pitch wheel bends the note by up to 2 semitones");
  }

  // A signed modulation output goes out as pitch bend (default) or as two CCs.
  {
    auto rec = std::make_unique<RecorderModule>();
    RecorderModule* module = rec.get();
    lambda::ModuleProcessor proc(std::move(rec));
    proc.setPlayConfigDetails(0, proc.getTotalNumOutputChannels(), 48000.0, 256);
    proc.prepareToPlay(48000.0, 256);

    // What the host sees after the value has had time to reach the output.
    struct Seen { int bend = -1, cc20 = -1, cc21 = -1, bendChannel = -1; };
    auto run = [&](float value) {
      module->modValue = value;
      Seen seen;
      for (int pass = 0; pass < 8; ++pass) {  // the value reaches the module after the latency
        juce::AudioBuffer<float> buf(proc.getTotalNumOutputChannels(), 256);
        buf.clear();
        juce::MidiBuffer midi;
        proc.processBlock(buf, midi);
        for (const auto meta : midi) {
          const auto m = meta.getMessage();
          if (m.isPitchWheel()) { seen.bend = m.getPitchWheelValue(); seen.bendChannel = m.getChannel(); }
          if (m.isController() && m.getControllerNumber() == 20) seen.cc20 = m.getControllerValue();
          if (m.isController() && m.getControllerNumber() == 21) seen.cc21 = m.getControllerValue();
        }
      }
      return seen;
    };

    const Seen neg = run(-0.5f), pos = run(0.25f), zero = run(0.0f);
    std::printf("-- pitch bend: -0.5 -> %d, 0 -> %d, +0.25 -> %d (channel %d)\n", neg.bend,
                zero.bend, pos.bend, neg.bendChannel);
    check(std::abs(neg.bend - 4096) <= 2, "pitch bend carries a negative value below centre");
    check(zero.bend == 8192, "pitch bend centre is zero");
    check(std::abs(pos.bend - 10240) <= 2, "pitch bend carries a positive value above centre");
    check(neg.bendChannel == 1 && neg.cc20 == -1, "output 1 uses MIDI channel 1 and no CC by default");

    setPlain(proc, "mod_transport", 1.0f);  // CC pair
    const Seen n2 = run(-0.5f), p2 = run(0.25f);
    std::printf("-- CC pair: -0.5 -> %d/%d, +0.25 -> %d/%d\n", n2.cc20, n2.cc21, p2.cc20, p2.cc21);
    check(n2.cc20 == 0 && std::abs(n2.cc21 - 64) <= 1, "CC pair: a negative value is sent on the negative CC");
    check(std::abs(p2.cc20 - 32) <= 1 && p2.cc21 == 0, "CC pair: a positive value is sent on the positive CC");
  }

  // The host's tempo and beat position reach the module.
  {
    auto rec = std::make_unique<RecorderModule>();
    RecorderModule* module = rec.get();
    lambda::ModuleProcessor proc(std::move(rec));
    FixedPlayHead playHead;
    proc.setPlayHead(&playHead);
    proc.setPlayConfigDetails(0, proc.getTotalNumOutputChannels(), 48000.0, 256);
    proc.prepareToPlay(48000.0, 256);
    juce::AudioBuffer<float> buf(proc.getTotalNumOutputChannels(), 256);
    buf.clear();
    juce::MidiBuffer midi;
    proc.processBlock(buf, midi);
    std::printf("-- transport: bpm %.1f, beat %.4f, playing %d\n", module->firstBpm, module->firstPpq, module->firstPlaying);
    check(module->sawTransport && module->firstBpm == 120.0 && std::fabs(module->firstPpq - 8.0) < 0.01 &&
              module->firstPlaying,
          "host tempo, beat position and play state reach the module");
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
