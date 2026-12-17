#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <vector>

#include "../marbles_module.h"

using lambda::MarblesModule;
using lambda::NoteEvent;
using lambda::ProcessBlock;

namespace {
int failures = 0;
void check(bool ok, const char* what) {
  std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) ++failures;
}

struct Run {
  std::vector<std::vector<float>> out;  // T1 T2 T3 X1 X2 X3 Y
  double sr = 32000.0;
};

struct Cfg {
  std::vector<std::pair<int, float>> set;  // parameter overrides
  bool hostValid = false;
  std::vector<double> noteTimes;
  double seconds = 10.0;
};

Run render(const Cfg& c) {
  MarblesModule m;
  m.prepare();
  std::vector<float> p;
  for (const auto& i : m.info().params) p.push_back(i.defaultValue);
  for (auto& kv : c.set) p[kv.first] = kv.second;
  Run r;
  r.sr = m.info().nativeSampleRate;
  const int total = static_cast<int>(r.sr * c.seconds);
  r.out.assign(7, std::vector<float>(total, 0.0f));
  const int block = 100;  // not a multiple of the native 5
  for (int pos = 0; pos < total; pos += block) {
    const int n = std::min(block, total - pos);
    float* outs[7];
    for (int k = 0; k < 7; ++k) outs[k] = r.out[k].data() + pos;
    std::vector<NoteEvent> ev;
    for (double t : c.noteTimes) {
      const int at = static_cast<int>(t * r.sr);
      if (at >= pos && at < pos + n) ev.push_back({at - pos, true, 60.0f, 1.0f});
    }
    ProcessBlock b;
    b.audioOut = outs;
    b.numAudioOut = 7;
    b.numSamples = n;
    b.paramValues = p.data();
    b.notes = ev.data();
    b.numNotes = static_cast<int>(ev.size());
    b.transport.valid = c.hostValid;
    b.transport.playing = c.hostValid;
    b.transport.ppqValid = c.hostValid;
    b.transport.bpm = 120.0;
    b.transport.ppqStart = (static_cast<double>(pos) / r.sr) * 2.0;
    m.process(b);
  }
  return r;
}

std::vector<size_t> risingEdges(const std::vector<float>& v) {
  std::vector<size_t> e;
  for (size_t i = 1; i < v.size(); ++i) {
    if (v[i] > 0.5f && v[i - 1] <= 0.5f) e.push_back(i);
  }
  return e;
}
}  // namespace

int main() {
  setvbuf(stdout, nullptr, _IONBF, 0);
  using M = MarblesModule;
  const double secs = 10.0;

  // Free clock: the default rate is 2 Hz on T2; +12 semitones doubles it.
  Cfg freeCfg;
  Run base = render(freeCfg);
  const size_t t2 = risingEdges(base.out[1]).size();
  std::printf("      free clock: %.2f Hz on T2\n", t2 / secs);
  check(t2 >= 18 && t2 <= 22, "free clock runs at 2 Hz at the default rate");
  Cfg fast;
  fast.set = {{M::kRate, 12}};
  const size_t t2fast = risingEdges(render(fast).out[1]).size();
  check(t2fast >= 36 && t2fast <= 42, "Rate +12 semitones doubles the clock");
  check(risingEdges(base.out[0]).size() > 3 && risingEdges(base.out[2]).size() > 3,
        "T1 and T3 both fire");

  // The voltages are random, in range, and change from step to step.
  bool inRange = true;
  std::set<int> distinct;
  for (int c = 3; c < 7; ++c) {
    for (float x : base.out[c]) inRange = inRange && std::isfinite(x) && std::fabs(x) <= 1.0f;
  }
  for (size_t e : risingEdges(base.out[1])) {
    if (e + 200 < base.out[3].size()) distinct.insert(static_cast<int>(base.out[3][e + 200] * 100));
  }
  std::printf("      X1 took %zu different values\n", distinct.size());
  check(inRange, "X1, X2, X3 and Y are finite and within +/-5 V");
  check(distinct.size() >= 8, "X1 gives a new random value at the clock");

  // Same seed, same music.
  check(render(freeCfg).out[3] == base.out[3], "two runs are identical (fixed seed)");

  // Deja vu locked with a loop of one step: the same value comes back.
  Cfg loop;
  loop.set = {{M::kXDejaVu, 2}, {M::kTDejaVu, 2}, {M::kLength, 0.0f}, {M::kXSteps, 1.0f}};
  Run looped = render(loop);
  std::set<int> loopValues;
  size_t skip = 0;
  for (size_t e : risingEdges(looped.out[1])) {
    if (++skip > 4 && e + 2000 < looped.out[3].size()) {
      loopValues.insert(static_cast<int>(looped.out[3][e + 2000] * 20));
    }
  }
  std::printf("      locked one-step loop: X1 took %zu values\n", loopValues.size());
  check(loopValues.size() <= 2, "Deja vu locked with length 1 repeats the value");

  // Host tempo: 1/4 at 120 bpm is a clock every 0.5 s, locked.
  Cfg host;
  host.hostValid = true;
  host.set = {{M::kClock, 1}};
  Run hosted = render(host);
  auto he = risingEdges(hosted.out[1]);
  bool even = he.size() >= 15;
  for (size_t i = 3; i < he.size(); ++i) {
    even = even && std::fabs((he[i] - he[i - 1]) / hosted.sr - 0.5) < 0.002;
  }
  check(even, "host tempo 1/4 at 120 bpm: T2 every 0.5 s");
  host.set = {{M::kClock, 1}, {M::kDivision, 6}};  // 1/8
  const size_t eighth = risingEdges(render(host).out[1]).size();
  check(eighth >= 36 && eighth <= 42, "host tempo 1/8: twice as fast");
  host.hostValid = false;
  const size_t noTempo = risingEdges(render(host).out[1]).size();
  check(noTempo >= 18 && noTempo <= 22, "no host tempo: falls back to the free clock");

  // MIDI notes as the clock.
  Cfg notes;
  notes.set = {{M::kClock, 2}};
  for (int i = 0; i < 20; ++i) notes.noteTimes.push_back(0.5 * i);
  const size_t ne = risingEdges(render(notes).out[1]).size();
  check(ne >= 18 && ne <= 21, "a note every 0.5 s clocks T2 at 2 Hz");

  std::printf("%s\n", failures == 0 ? "ALL PASS" : "SOME FAILED");
  return failures == 0 ? 0 : 1;
}
