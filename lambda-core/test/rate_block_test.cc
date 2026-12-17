// Tests for RateBlockAdapter, using a fake module so no upstream code is involved.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "lambda/module.h"
#include "lambda/rate_block_adapter.h"

using namespace lambda;

namespace {

int failures = 0;

void check(bool ok, const char* what) {
  std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) ++failures;
}

constexpr double kPi = 3.14159265358979323846;
constexpr float kAmp = 0.5f;

// A sine at param 0 (Hz) while a note is held. Native 48 kHz, 12-sample blocks.
// Requires every call to be exactly nativeBlockSize long, as the adapter promises.
class FakeModule : public Module {
 public:
  FakeModule() {
    info_.id = "fake";
    info_.name = "Fake";
    info_.nativeSampleRate = 48000.0;
    info_.nativeBlockSize = 12;
    info_.acceptsNotes = true;
    ParamInfo p;
    p.id = "freq";
    p.name = "Freq";
    p.minValue = 20;
    p.maxValue = 24000;
    p.defaultValue = 1000;
    info_.params.push_back(p);
    info_.audioPorts.push_back({"main", "Main", 1, false});
  }
  const ModuleInfo& info() const override { return info_; }
  void prepare() override {}
  void reset() override { phase_ = 0.0; gate_ = false; wrongBlockSize = false; }
  void process(const ProcessBlock& b) override {
    if (b.numSamples != info_.nativeBlockSize) wrongBlockSize = true;
    if (b.transport.valid) ppqLog.push_back(b.transport.ppqStart);
    int next = 0;
    for (int i = 0; i < b.numSamples; ++i) {
      while (next < b.numNotes && b.notes[next].sampleOffset <= i) {
        gate_ = b.notes[next].on;
        if (gate_) phase_ = 0.0;
        ++next;
      }
      b.audioOut[0][i] = gate_ ? kAmp * static_cast<float>(std::sin(phase_)) : 0.0f;
      const double bend = std::pow(2.0, b.pitchBendSemitones / 12.0);
      phase_ += 2.0 * kPi * b.paramValues[0] * bend / info_.nativeSampleRate;
    }
  }
  bool wrongBlockSize = false;
  std::vector<double> ppqLog;  // beat position at the start of each native block

 private:
  ModuleInfo info_;
  double phase_ = 0.0;
  bool gate_ = false;
};

struct Result {
  std::vector<float> out;
  int latency = 0;
  bool blockSizeOk = true;
  std::vector<double> ppqLog;
};

// Plays one note (on at noteAt host samples) for `seconds`, in host blocks of `blockSize`.
Result render(double hostRate, int blockSize, float freq, int noteAt, double seconds,
              float bend = 0.0f, bool withTransport = false) {
  FakeModule module;
  module.prepare();
  RateBlockAdapter adapter(module);
  adapter.prepare(hostRate);

  Result r;
  r.latency = adapter.latencySamples();
  const int total = static_cast<int>(hostRate * seconds);
  r.out.assign(total, 0.0f);
  const NoteEvent on{0, true, 60.0f, 1.0f};

  for (int pos = 0; pos < total; pos += blockSize) {
    const int n = std::min(blockSize, total - pos);
    float* outs[1] = {r.out.data() + pos};
    NoteEvent ev = on;
    const bool hasNote = noteAt >= pos && noteAt < pos + n;
    ev.sampleOffset = noteAt - pos;
    ProcessBlock b;
    b.audioOut = outs;
    b.numAudioOut = 1;
    b.numSamples = n;
    b.pitchBendSemitones = bend;
    if (withTransport) {  // 120 bpm, starting at beat 8, playing
      b.transport.valid = b.transport.ppqValid = b.transport.playing = true;
      b.transport.bpm = 120.0;
      b.transport.ppqStart = 8.0 + (pos / hostRate) * 120.0 / 60.0;
    }
    b.paramValues = &freq;
    b.notes = hasNote ? &ev : nullptr;
    b.numNotes = hasNote ? 1 : 0;
    adapter.process(b);
  }
  r.blockSizeOk = !module.wrongBlockSize;
  r.ppqLog = module.ppqLog;
  return r;
}

// Amplitude of the steady part (RMS * sqrt 2), between 0.3 s and 0.9 s.
double amplitude(const Result& r, double hostRate) {
  const int a = static_cast<int>(hostRate * 0.3), z = static_cast<int>(hostRate * 0.9);
  double sum = 0.0;
  for (int i = a; i < z; ++i) sum += static_cast<double>(r.out[i]) * r.out[i];
  return std::sqrt(sum / (z - a)) * std::sqrt(2.0);
}

double db(double ratio) { return 20.0 * std::log10(std::max(ratio, 1e-9)); }

}  // namespace

int main() {
  const double rates[] = {44100.0, 48000.0, 88200.0, 96000.0};
  const int blockSizes[] = {37, 64, 441};

  for (double rate : rates) {
    char label[160];
    const Result r = render(rate, 64, 1000.0f, 1000, 1.0);
    const double amp = amplitude(r, rate);

    bool finite = true;
    for (float s : r.out) finite = finite && std::isfinite(s);

    // Frequency from zero crossings between 0.3 s and 0.9 s.
    const int a = static_cast<int>(rate * 0.3), z = static_cast<int>(rate * 0.9);
    int crossings = 0;
    for (int i = a + 1; i < z; ++i) crossings += (r.out[i - 1] < 0.0f) != (r.out[i] < 0.0f);
    const double freq = crossings / 2.0 / ((z - a) / rate);

    // The note was placed at host sample 1000; sound should start there + latency.
    int first = -1;
    for (size_t i = 0; i < r.out.size(); ++i) {
      if (std::fabs(r.out[i]) > 0.05f) { first = static_cast<int>(i); break; }
    }
    const int expectedFirst = 1000 + r.latency + static_cast<int>(std::ceil(rate / 48000.0));
    const int onsetError = first - expectedFirst;

    std::printf("-- host %.0f Hz: latency %d, amplitude %.4f, freq %.1f Hz, onset error %d\n",
                rate, r.latency, amp, freq, onsetError);
    std::snprintf(label, sizeof label, "%.0f Hz: output finite", rate);
    check(finite, label);
    std::snprintf(label, sizeof label, "%.0f Hz: module only ever called with native block size", rate);
    check(r.blockSizeOk, label);
    std::snprintf(label, sizeof label, "%.0f Hz: 1 kHz tone at the right pitch (+/-0.5%%)", rate);
    check(std::fabs(freq - 1000.0) < 5.0, label);
    std::snprintf(label, sizeof label, "%.0f Hz: level preserved (+/-0.1 dB)", rate);
    check(std::fabs(db(amp / kAmp)) < 0.1, label);
    std::snprintf(label, sizeof label, "%.0f Hz: note starts on time (+/-3 host samples)", rate);
    check(first >= 0 && std::abs(onsetError) <= 3, label);
  }

  // Output must not depend on how the host happens to split its blocks.
  for (double rate : {44100.0, 96000.0}) {
    const Result base = render(rate, blockSizes[0], 1000.0f, 1000, 0.5);
    for (int bs : blockSizes) {
      const Result other = render(rate, bs, 1000.0f, 1000, 0.5);
      double maxDiff = 0.0;
      for (size_t i = 0; i < base.out.size(); ++i)
        maxDiff = std::max(maxDiff, static_cast<double>(std::fabs(base.out[i] - other.out[i])));
      char label[160];
      std::snprintf(label, sizeof label, "%.0f Hz: block size %d gives identical audio to %d",
                    rate, bs, blockSizes[0]);
      check(maxDiff == 0.0, label);
    }
  }

  // Filter quality at 44.1 kHz host (the hard case: the filter must sit below 22.05 kHz).
  // Sound above the host Nyquist must not fold back in; sound below it must pass.
  struct Probe { float hz; double maxDb; double minDb; const char* what; };
  const Probe probes[] = {
      {10000.0f, 0.1, -0.1, "10 kHz passes (+/-0.1 dB)"},
      {16000.0f, 0.5, -0.5, "16 kHz passes (+/-0.5 dB)"},
      {23500.0f, -12.0, -200.0, "23.5 kHz (above host Nyquist) is down at least 12 dB"},
  };
  for (const Probe& p : probes) {
    const Result r = render(44100.0, 64, p.hz, 1000, 1.0);
    const double g = db(amplitude(r, 44100.0) / kAmp);
    std::printf("-- 44100 Hz host, %.0f Hz tone: gain %.2f dB\n", p.hz, g);
    check(g <= p.maxDb && g >= p.minDb, p.what);
  }

  // The host's beat position reaches the module at the start of each native block,
  // whatever the host rate or block size: beat = 8 + (native sample / 48000) * 2.
  for (double rate : {44100.0, 48000.0, 96000.0}) {
    for (int bs : {37, 441}) {
      const Result r = render(rate, bs, 1000.0f, 1000, 0.5, 0.0f, true);
      double worst = 0.0;
      for (size_t j = 0; j < r.ppqLog.size(); ++j) {
        const double expected = 8.0 + (static_cast<double>(j) * 12.0 / 48000.0) * 2.0;
        worst = std::max(worst, std::fabs(r.ppqLog[j] - expected));
      }
      char label[160];
      std::snprintf(label, sizeof label, "%.0f Hz, block %d: beat position follows the host tempo (worst error %.1e beats)", rate, bs, worst);
      check(r.ppqLog.size() > 100 && worst < 1e-6, label);
    }
  }

  // The pitch wheel reaches the module: +12 semitones doubles the frequency.
  {
    const Result r = render(44100.0, 64, 1000.0f, 1000, 1.0, 12.0f);
    const int a = static_cast<int>(44100 * 0.3), z = static_cast<int>(44100 * 0.9);
    int crossings = 0;
    for (int i = a + 1; i < z; ++i) crossings += (r.out[i - 1] < 0.0f) != (r.out[i] < 0.0f);
    const double freq = crossings / 2.0 / ((z - a) / 44100.0);
    std::printf("-- pitch bend +12 semitones: %.1f Hz\n", freq);
    check(std::fabs(freq - 2000.0) < 10.0, "pitch bend of +12 semitones doubles the frequency");
  }

  return failures == 0 ? 0 : 1;
}
