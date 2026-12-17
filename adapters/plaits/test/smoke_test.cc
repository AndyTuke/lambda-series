// Smoke test: Plaits renders finite, audible sound at the right pitch.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "../plaits_module.h"

using lambda::NoteEvent;
using lambda::PlaitsModule;
using lambda::ProcessBlock;

namespace {

int failures = 0;

void check(bool ok, const char* what) {
  std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) ++failures;
}

}  // namespace

int main() {
  PlaitsModule module;
  module.prepare();
  const auto& info = module.info();

  // Defaults, then a pure sine from the FM engine: timbre 0 (no modulation
  // depth), morph 0 (no feedback), long decay so the note sustains.
  std::vector<float> params;
  for (const auto& p : info.params) params.push_back(p.defaultValue);
  params[PlaitsModule::kEngine] = 10.0f;  // FM
  params[PlaitsModule::kTimbre] = 0.0f;
  params[PlaitsModule::kMorph] = 0.0f;
  params[PlaitsModule::kDecay] = 1.0f;

  const double sr = info.nativeSampleRate;
  const int total = static_cast<int>(sr * 0.5);
  const int block_size = 100;  // not a multiple of 12, exercises the chunking
  std::vector<float> out(total, 0.0f), aux(total, 0.0f);

  const NoteEvent on{0, true, 69.0f, 1.0f};  // A4 = 440 Hz
  bool finite = true;
  float peak = 0.0f;

  for (int pos = 0; pos < total; pos += block_size) {
    const int n = std::min(block_size, total - pos);
    float* outs[2] = {out.data() + pos, aux.data() + pos};
    ProcessBlock b;
    b.audioOut = outs;
    b.numAudioOut = 2;
    b.numSamples = n;
    b.paramValues = params.data();
    b.notes = pos == 0 ? &on : nullptr;
    b.numNotes = pos == 0 ? 1 : 0;
    module.process(b);
  }

  for (float s : out) {
    if (!std::isfinite(s)) finite = false;
    peak = std::max(peak, std::fabs(s));
  }

  // Zero-crossing frequency between 0.1 s and 0.4 s.
  const int a = static_cast<int>(sr * 0.1), z = static_cast<int>(sr * 0.4);
  int crossings = 0;
  for (int i = a + 1; i < z; ++i) {
    if ((out[i - 1] < 0.0f) != (out[i] < 0.0f)) ++crossings;
  }
  const double freq = crossings / 2.0 / ((z - a) / sr);

  std::printf("peak=%.3f  measured=%.1f Hz (expected 440)\n", peak, freq);
  check(finite, "all samples finite");
  check(peak > 0.05f, "output is audible");
  check(std::fabs(freq - 440.0) < 440.0 * 0.03, "MIDI note 69 plays at 440 Hz (+/-3%)");
  return failures == 0 ? 0 : 1;
}
