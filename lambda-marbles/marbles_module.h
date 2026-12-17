// Adapter: Marbles DSP (upstream marbles::TGenerator and XYGenerator) behind lambda::Module.
//
// Based on Marbles by Emilie Gillet / Mutable Instruments (MIT licence).
// See THIRD_PARTY_LICENSES.md. "Random Sampler" is a working title: the upstream
// project asks that derivative works do not reuse the module name.
//
// Outputs, as on the hardware: three gates (T1, T2, T3) and four random voltages
// (X1, X2, X3 and Y). Seven mono audio outputs (a gate is 0 or 1; a voltage is
// volts / 5, so +/-5 V is +/-1) and seven signed modulation outputs.
//
// Clock source for the T section:
//   Free        its own clock, from the Rate knob.
//   Host tempo  a pulse train locked to the host beat position at the chosen Division;
//               the Rate knob then picks a ratio of it, as with an external clock.
//               Runs on at the tempo while stopped; falls back to Free with no tempo.
//   MIDI notes  every note-on is a clock pulse.
// The X and Y section follows the T section (T1, T2 and T3 together, or one of them).
// The random stream is seeded the same way every time, so a project plays back alike.
#pragma once

#include <array>
#include <memory>

#include "lambda/module.h"

namespace marbles {
class RandomGenerator;
class RandomStream;
class TGenerator;
class XYGenerator;
}

namespace lambda {

class MarblesModule : public Module {
 public:
  enum Param {
    kClock,
    kDivision,
    kXyClock,
    kTModel,
    kTRange,
    kRate,
    kTBias,
    kJitter,
    kTDejaVu,
    kPulseWidth,
    kPulseWidthSpread,
    kDejaVu,
    kLength,
    kXControl,
    kXRange,
    kXScale,
    kXSpread,
    kXBias,
    kXSteps,
    kXDejaVu,
    kYSpread,
    kYBias,
    kYSteps,
    kYDivider,
    kYRange,
    kNumParams
  };
  // Outputs: T1, T2, T3, X1, X2, X3, Y.
  static constexpr int kNumOutputs = 7;

  MarblesModule();
  ~MarblesModule() override;

  const ModuleInfo& info() const override { return info_; }
  void prepare() override;
  void reset() override;
  void process(const ProcessBlock& block) override;
  const PanelLayout* panelLayout() const override;

 private:
  ModuleInfo info_;
  std::unique_ptr<marbles::RandomGenerator> randomGenerator_;
  std::unique_ptr<marbles::RandomStream> randomStream_;
  std::unique_ptr<marbles::TGenerator> tGenerator_;
  std::unique_ptr<marbles::XYGenerator> xyGenerator_;
  unsigned char previousClock_ = 0;  // stmlib::GateFlags of the last clock sample
  int clockPulseLeft_ = 0;           // samples left of the current note-on pulse
  double freePhase_ = 0.0;           // host-tempo phase while the transport is stopped
};

}  // namespace lambda
