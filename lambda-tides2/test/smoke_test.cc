// Smoke test: the slope generator runs finite, audible and at the right rate.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "../tides2_module.h"

using lambda::NoteEvent;
using lambda::ProcessBlock;
using lambda::Tides2Module;

namespace {

int failures = 0;

void check(bool ok, const char* what) {
  std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) ++failures;
}

struct Settings {
  float range = 1, ramp = 1, output = 2, frequency = 0, track = 0;
  float slope = 0.5f, shape = 0.5f, smoothness = 0.5f, shift = 0.5f;
  float clock = 0, division = 5;  // clock source (0 free, 1 host tempo, 2 notes); 1/4 note
  // Host transport (clock = 1): 120 bpm from beat `ppq0`.
  bool hostValid = false, hostPlaying = true;
  double ppq0 = 0.0;
  std::vector<double> noteTimes;  // seconds of note-ons (the note-on clock)
};

// Renders `seconds` of output channel 0..3 at the native rate. A note on at t=0
// (and off at offSeconds, if >= 0) acts as the gate.
std::vector<std::vector<float>> render(const Settings& s, double seconds, bool noteOn,
                                       double offSeconds = -1.0, float noteNumber = 60.0f) {
  Tides2Module module;
  module.prepare();
  std::vector<float> p;
  for (const auto& info : module.info().params) p.push_back(info.defaultValue);
  p[Tides2Module::kRange] = s.range;
  p[Tides2Module::kRampMode] = s.ramp;
  p[Tides2Module::kOutputMode] = s.output;
  p[Tides2Module::kFrequency] = s.frequency;
  p[Tides2Module::kTrackPitch] = s.track;
  p[Tides2Module::kSlope] = s.slope;
  p[Tides2Module::kShape] = s.shape;
  p[Tides2Module::kSmoothness] = s.smoothness;
  p[Tides2Module::kShift] = s.shift;
  p[Tides2Module::kClock] = s.clock;
  p[Tides2Module::kDivision] = s.division;

  const double sr = module.info().nativeSampleRate;
  const int total = static_cast<int>(sr * seconds);
  const int offAt = offSeconds >= 0 ? static_cast<int>(sr * offSeconds) : -1;
  std::vector<std::vector<float>> out(4, std::vector<float>(total, 0.0f));
  const int block = 100;  // not a multiple of the native 8: exercises the chunking
  for (int pos = 0; pos < total; pos += block) {
    const int n = std::min(block, total - pos);
    float* outs[4] = {out[0].data() + pos, out[1].data() + pos, out[2].data() + pos,
                      out[3].data() + pos};
    NoteEvent events[16];
    int numEvents = 0;
    for (double t : s.noteTimes) {
      const int at = static_cast<int>(sr * t);
      if (at >= pos && at < pos + n && numEvents < 14) {
        events[numEvents++] = {at - pos, true, noteNumber, 1.0f};
        events[numEvents++] = {std::min(at - pos + 1, n - 1), false, noteNumber, 0.0f};
      }
    }
    if (noteOn && pos == 0) events[numEvents++] = {0, true, noteNumber, 1.0f};
    if (offAt >= pos && offAt < pos + n) events[numEvents++] = {offAt - pos, false, noteNumber, 0.0f};
    ProcessBlock b;
    b.audioOut = outs;
    b.numAudioOut = 4;
    b.numSamples = n;
    b.paramValues = p.data();
    b.notes = events;
    b.numNotes = numEvents;
    if (s.hostValid) {
      b.transport.valid = b.transport.ppqValid = true;
      b.transport.playing = s.hostPlaying;
      b.transport.bpm = 120.0;
      b.transport.ppqStart = s.ppq0 + (pos / sr) * 2.0;  // 2 beats per second
    }
    module.process(b);
  }
  return out;
}

// Cycles per second of a signal, from upward crossings of its own mean.
double frequencyOf(const std::vector<float>& x, double sr, double from, double to) {
  const int a = static_cast<int>(sr * from), z = static_cast<int>(sr * to);
  double mean = 0.0;
  for (int i = a; i < z; ++i) mean += x[i];
  mean /= (z - a);
  int crossings = 0;
  for (int i = a + 1; i < z; ++i) crossings += (x[i - 1] < mean) && (x[i] >= mean);
  return crossings / ((z - a) / sr);
}

bool allFinite(const std::vector<std::vector<float>>& o) {
  for (const auto& ch : o)
    for (float s : ch)
      if (!std::isfinite(s)) return false;
  return true;
}

}  // namespace

int main() {
  const double sr = 62500.0;

  {  // Looping LFO, control range: 2 Hz at zero transposition, 4 Hz one octave up.
    Settings s;
    auto o = render(s, 6.0, false);
    float lo = 1e9f, hi = -1e9f;
    for (float v : o[0]) { lo = std::min(lo, v); hi = std::max(hi, v); }
    const double f0 = frequencyOf(o[0], sr, 1.0, 5.0);
    s.frequency = 12;
    const double f12 = frequencyOf(render(s, 6.0, false)[0], sr, 1.0, 5.0);
    std::printf("-- looping LFO: swing %.2f..%.2f, %.2f Hz, +12 st %.2f Hz\n", lo, hi, f0, f12);
    check(allFinite(o), "LFO output finite");
    check(hi - lo > 0.8f, "LFO output swings (audible/usable level)");
    check(std::fabs(f0 - 2.0) < 0.06, "control range plays at 2 Hz (+/-3%)");
    check(std::fabs(f12 - 4.0) < 0.12, "+12 semitones doubles the rate");
  }

  {  // Audio range: C3 root, +21 semitones is 440 Hz.
    Settings s;
    s.range = 2;
    s.frequency = 21;
    auto o = render(s, 1.0, false);
    const double f = frequencyOf(o[0], sr, 0.2, 0.8);
    std::printf("-- audio range: %.1f Hz\n", f);
    check(std::fabs(f - 440.0) < 440.0 * 0.03, "audio range +21 semitones plays at 440 Hz (+/-3%)");
  }

  {  // Track pitch: MIDI note 60 sits an octave above the C3 root.
    Settings s;
    s.range = 2;
    s.track = 1;
    auto o = render(s, 1.0, true, -1.0, 60.0f);
    const double f = frequencyOf(o[0], sr, 0.2, 0.8);
    std::printf("-- track pitch, note 60: %.1f Hz (expected 261.6)\n", f);
    check(std::fabs(f - 261.6) < 261.6 * 0.03, "MIDI note 60 plays at middle C when tracking pitch");
  }

  {  // AD envelope: a note triggers one rise and fall, then rests at zero.
    Settings s;
    s.ramp = 0;
    s.output = 2;  // slope/phase: channel 0 is the plain envelope
    auto o = render(s, 4.0, true, 0.1);
    float peak = 0.0f;
    for (float v : o[0]) peak = std::max(peak, std::fabs(v));
    float tail = 0.0f;
    for (int i = static_cast<int>(sr * 3.5); i < static_cast<int>(o[0].size()); ++i)
      tail = std::max(tail, std::fabs(o[0][i]));
    std::printf("-- AD envelope: peak %.2f, tail %.4f\n", peak, tail);
    check(allFinite(o), "envelope output finite");
    check(peak > 0.5f, "a note triggers the envelope");
    check(tail < 0.02f, "the envelope returns to rest");
  }

  {  // No note, AD mode: nothing is triggered, so the output stays silent.
    Settings s;
    s.ramp = 0;
    auto o = render(s, 1.0, false);
    float peak = 0.0f;
    for (float v : o[0]) peak = std::max(peak, std::fabs(v));
    check(peak < 0.02f, "AD mode is silent until triggered");
  }

  {  // Host tempo: 1/4 note at 120 bpm is a 0.5 s cycle (2 Hz), locked to the beat position.
    Settings s;
    s.clock = 1;
    s.hostValid = true;
    auto a = render(s, 6.0, false);
    const double f = frequencyOf(a[0], sr, 1.0, 5.0);
    s.ppq0 = 0.5;  // half a beat later = half a cycle of phase
    auto b = render(s, 6.0, false);
    // Waveform b at time t equals waveform a at t + 0.25 s if both follow the beat.
    const int shift = static_cast<int>(sr * 0.25);
    double worst = 0.0;
    for (int i = static_cast<int>(sr * 1.0); i < static_cast<int>(sr * 5.0); ++i)
      worst = std::max(worst, static_cast<double>(std::fabs(b[0][i] - a[0][i + shift])));
    std::printf("-- host tempo: %.2f Hz, phase-lock error %.4f\n", f, worst);
    check(std::fabs(f - 2.0) < 0.04, "host tempo, 1/4 at 120 bpm runs at 2 Hz");
    check(worst < 0.01, "host tempo output is locked to the host beat position");

    s.ppq0 = 0.0;
    s.hostPlaying = false;
    const double fStopped = frequencyOf(render(s, 6.0, false)[0], sr, 1.0, 5.0);
    std::printf("-- host tempo, transport stopped: %.2f Hz\n", fStopped);
    check(std::fabs(fStopped - 2.0) < 0.04, "host tempo keeps running at the tempo while stopped");

    Settings eighth = s;
    eighth.hostPlaying = true;
    eighth.division = 6;  // 1/8 note
    const double f8 = frequencyOf(render(eighth, 6.0, false)[0], sr, 1.0, 5.0);
    check(std::fabs(f8 - 4.0) < 0.08, "division 1/8 doubles the rate");

    Settings noTempo;  // host tempo chosen but the host gives none: falls back to Free (2 Hz)
    noTempo.clock = 1;
    const double fFree = frequencyOf(render(noTempo, 6.0, false)[0], sr, 1.0, 5.0);
    check(std::fabs(fFree - 2.0) < 0.06, "no host tempo falls back to the free-running rate");
  }

  {  // MIDI note-ons as the clock: a note every 0.5 s (2 Hz), at ratios 1 and 2.
    Settings s;
    s.clock = 2;
    for (double t = 0.1; t < 8.0; t += 0.5) s.noteTimes.push_back(t);
    const double f1 = frequencyOf(render(s, 8.0, false)[0], sr, 3.0, 7.5);
    s.frequency = 20;  // the knob picks the clock ratio: x2
    const double f2 = frequencyOf(render(s, 8.0, false)[0], sr, 3.0, 7.5);
    std::printf("-- note-on clock: x1 %.2f Hz, x2 %.2f Hz\n", f1, f2);
    check(std::fabs(f1 - 2.0) < 0.1, "note-ons every 0.5 s clock the cycle at 2 Hz");
    check(std::fabs(f2 - 4.0) < 0.2, "the Frequency knob sets the clock ratio (x2 gives 4 Hz)");
  }

  return failures == 0 ? 0 : 1;
}
