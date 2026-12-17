// Smoke test: the segment generator runs finite, audible, and its gates and groups work.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "../stages_module.h"

using lambda::NoteEvent;
using lambda::ProcessBlock;
using lambda::StagesModule;

namespace {

int failures = 0;

void check(bool ok, const char* what) {
  std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) ++failures;
}

struct Channel {
  int type = 0, gate = 0;  // type: Ramp, Step, Hold, Alt; gate: None, Note, Host clock
  bool loop = false;
  float level = 0.5f, shape = 0.5f;
};

struct Settings {
  Channel ch[StagesModule::kNumChannels];
  float division = 5;  // 1/4 note
  bool hostValid = false;
  double offSeconds = -1.0;  // note-off time (note-on is at 0); negative: never
  bool noteOn = true;
};

std::vector<std::vector<float>> render(const Settings& s, double seconds) {
  StagesModule module;
  module.prepare();
  std::vector<float> p;
  for (const auto& info : module.info().params) p.push_back(info.defaultValue);
  p[StagesModule::kDivision] = s.division;
  for (int c = 0; c < StagesModule::kNumChannels; ++c) {
    p[StagesModule::paramIndex(c, StagesModule::kType)] = static_cast<float>(s.ch[c].type);
    p[StagesModule::paramIndex(c, StagesModule::kLoop)] = s.ch[c].loop ? 1.0f : 0.0f;
    p[StagesModule::paramIndex(c, StagesModule::kGate)] = static_cast<float>(s.ch[c].gate);
    p[StagesModule::paramIndex(c, StagesModule::kLevel)] = s.ch[c].level;
    p[StagesModule::paramIndex(c, StagesModule::kShape)] = s.ch[c].shape;
  }

  const double sr = module.info().nativeSampleRate;
  const int total = static_cast<int>(sr * seconds);
  const int offAt = s.offSeconds >= 0 ? static_cast<int>(sr * s.offSeconds) : -1;
  std::vector<std::vector<float>> out(6, std::vector<float>(total, 0.0f));
  const int block = 100;  // not a multiple of the native 8: exercises the chunking
  for (int pos = 0; pos < total; pos += block) {
    const int n = std::min(block, total - pos);
    float* outs[6];
    for (int c = 0; c < 6; ++c) outs[c] = out[c].data() + pos;
    NoteEvent events[2];
    int numEvents = 0;
    if (pos == 0 && s.noteOn) events[numEvents++] = {0, true, 60.0f, 1.0f};
    if (offAt >= pos && offAt < pos + n) events[numEvents++] = {offAt - pos, false, 60.0f, 0.0f};
    ProcessBlock b;
    b.audioOut = outs;
    b.numAudioOut = 6;
    b.numSamples = n;
    b.paramValues = p.data();
    b.notes = events;
    b.numNotes = numEvents;
    b.transport.valid = s.hostValid;
    b.transport.playing = s.hostValid;
    b.transport.ppqValid = s.hostValid;
    b.transport.bpm = 120.0;
    b.transport.ppqStart = (static_cast<double>(pos) / sr) * 2.0;  // 120 bpm = 2 beats/s
    module.process(b);
  }
  return out;
}

// Every channel gets its own note gate, so none joins another's group.
void independent(Settings& s) {
  for (auto& c : s.ch) c.gate = 1;
}

bool allFinite(const std::vector<float>& v) {
  for (float x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

float peak(const std::vector<float>& v, size_t from = 0, size_t to = ~size_t(0)) {
  float m = 0.0f;
  for (size_t i = from; i < v.size() && i < to; ++i) m = std::max(m, std::fabs(v[i]));
  return m;
}

// Upward jumps of more than 0.5 in one sample: the starts of triggered envelopes.
int countJumps(const std::vector<float>& v) {
  int n = 0;
  for (size_t i = 1; i < v.size(); ++i) {
    if (v[i] - v[i - 1] > 0.5f) ++n;
  }
  return n;
}

}  // namespace

int main() {
  const double sr = 31250.0;

  // 1. Defaults: channel 1 is an envelope on the note gate; nothing runs without a note.
  {
    Settings s;
    independent(s);
    s.ch[0].level = 0.2f;  // a short decay
    s.noteOn = false;
    auto quiet = render(s, 1.0);
    check(allFinite(quiet[0]) && peak(quiet[0]) < 0.01f, "no note: the envelope stays at rest");
    s.noteOn = true;
    auto out = render(s, 4.0);
    bool finite = true;
    for (auto& ch : out) finite = finite && allFinite(ch);
    check(finite, "all six outputs finite");
    check(peak(out[0], 0, static_cast<size_t>(sr * 0.5)) > 0.9f, "note-on fires the envelope");
    check(peak(out[0], static_cast<size_t>(sr * 3.0)) < 0.1f, "the envelope decays away");
  }

  // 2. A channel with no gate and no group before it runs alone: a free-running LFO.
  {
    Settings s;
    s.ch[0].gate = 0;
    s.ch[0].loop = true;
    s.ch[0].level = 0.6f;
    s.noteOn = false;
    auto out = render(s, 4.0);
    float lo = 1.0f, hi = -1.0f;
    for (float x : out[0]) {
      lo = std::min(lo, x);
      hi = std::max(hi, x);
    }
    std::printf("      free-running LFO range %.2f..%.2f\n", lo, hi);
    check(allFinite(out[0]) && hi - lo > 0.5f, "free-running looping ramp is an LFO");
  }

  // 3. Host clock: an envelope retriggered by each beat division at 120 bpm.
  {
    Settings s;
    independent(s);
    s.ch[0].gate = 2;
    s.ch[0].level = 0.1f;
    s.hostValid = true;
    s.noteOn = false;
    auto out = render(s, 4.0);
    const int quarter = countJumps(out[0]);
    check(quarter >= 7 && quarter <= 9, "host clock 1/4 at 120 bpm: 2 triggers a second");
    s.division = 6;  // 1/8
    auto eighth = render(s, 4.0);
    const int e = countJumps(eighth[0]);
    check(e >= 15 && e <= 17, "host clock 1/8: twice as many");
    s.hostValid = false;
    auto none = render(s, 2.0);
    check(peak(none[0]) < 0.01f, "no host tempo: no clock");
  }

  // 4. Groups: channel 2 has no gate, so it continues channel 1's group as segment 2.
  {
    Settings s;
    s.ch[0] = {0, 1, false, 0.15f, 0.5f};  // Ramp, note gate
    s.ch[1] = {2, 0, false, 0.8f, 0.2f};   // Hold (high level, short time)
    auto out = render(s, 4.0);
    check(allFinite(out[1]), "chained channel is finite");
    check(peak(out[0]) > 0.5f, "chain: first segment runs");
    check(peak(out[1]) > 0.5f, "chain: the next channel is active while its segment runs");
  }

  // 5. The first channel reflects Alt mode as an audio-rate oscillator (single segment).
  {
    Settings s;
    s.ch[0] = {3, 0, true, 0.7f, 0.5f};  // Alt, no gate, loop: free-running oscillator
    s.noteOn = false;
    auto out = render(s, 1.0);
    check(allFinite(out[0]) && peak(out[0]) > 0.1f, "alt mode: free-running oscillator is audible");
  }

  std::printf("%s\n", failures == 0 ? "ALL PASS" : "SOME FAILED");
  return failures == 0 ? 0 : 1;
}
