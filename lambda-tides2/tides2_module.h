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
// also acts as the V/oct input.
//
// Clock source:
//   Free        runs from the Frequency knob.
//   Host tempo  locks to the host's beat position at the chosen note division (no
//               trigger from notes: the clock drives the cycle, as on the hardware
//               with a clock patched). Runs on at the tempo while the transport is
//               stopped, and falls back to Free if the host gives no tempo.
//   MIDI notes  every note-on is a clock pulse; the module measures the time between
//               pulses and runs at a ratio of it, set by the Frequency knob.
#pragma once

#include <memory>

#include "lambda/module.h"
#include "lambda/mono_notes.h"

namespace stmlib {
class HysteresisQuantizer2;
}

namespace tides {
class PolySlopeGenerator;
class RampExtractor;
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
    kClock,
    kDivision,
    kNumParams
  };
  static constexpr int kNumOutputs = 4;

  Tides2Module();
  ~Tides2Module() override;

  const ModuleInfo& info() const override { return info_; }
  void prepare() override;
  void reset() override;
  void process(const ProcessBlock& block) override;
  const PanelLayout* panelLayout() const override;

 private:
  ModuleInfo info_;
  std::unique_ptr<tides::PolySlopeGenerator> generator_;
  std::unique_ptr<tides::RampExtractor> extractor_;
  std::unique_ptr<stmlib::HysteresisQuantizer2> ratioQuantizer_;
  MonoNotes notes_;
  unsigned char previousGate_ = 0;   // stmlib::GateFlags of the last sample
  unsigned char previousClock_ = 0;  // same, for the note-on clock
  int clockPulseLeft_ = 0;           // samples left of the current note-on pulse
  int previousClockSource_ = -1;
  double freePhase_ = 0.0;           // host-tempo phase while the transport is stopped
  int previousOutputMode_ = -1;
};

}  // namespace lambda
