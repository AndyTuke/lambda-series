// Adapter: Tides 2 DSP (upstream tides::PolySlopeGenerator) behind lambda::Module.
//
// Based on Tides 2 by Emilie Gillet / Mutable Instruments (MIT licence).
// See THIRD_PARTY_LICENSES.md. "Poly Slope Generator" is a working title: the
// upstream project asks that derivative works do not reuse the module name.
//
// The upstream firmware runs at 62.5 kHz in 8-sample blocks; the plugin shell's
// RateBlockAdapter converts to and from the host.
//
// MIDI mapping: a held note is the gate (trigger) input; with "Track pitch" on, it
// also acts as the V/oct input. Not built yet: external clock / tempo sync.
#pragma once

#include <memory>

#include "lambda/module.h"
#include "lambda/mono_notes.h"

namespace tides {
class PolySlopeGenerator;
}

namespace lambda {

class Tides2Module : public Module {
 public:
  enum Param {
    kRange,
    kRampMode,
    kOutputMode,
    kFrequency,
    kSlope,
    kShape,
    kSmoothness,
    kShift,
    kTrackPitch,
    kNumParams
  };
  static constexpr int kNumOutputs = 4;

  Tides2Module();
  ~Tides2Module() override;

  const ModuleInfo& info() const override { return info_; }
  void prepare() override;
  void reset() override;
  void process(const ProcessBlock& block) override;

 private:
  ModuleInfo info_;
  std::unique_ptr<tides::PolySlopeGenerator> generator_;
  MonoNotes notes_;
  unsigned char previousGate_ = 0;  // stmlib::GateFlags of the last sample
  int previousOutputMode_ = -1;
};

}  // namespace lambda
