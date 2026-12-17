// Adapter: Stages DSP (upstream stages::SegmentGenerator) behind lambda::Module.
//
// Based on Stages by Emilie Gillet / Mutable Instruments (MIT licence).
// See THIRD_PARTY_LICENSES.md. "Segment Generator" is a working title: the
// upstream project asks that derivative works do not reuse the module name.
//
// Six channels, as on the hardware. Each has a segment type (Ramp, Step, Hold, Alt),
// a loop flag, and the two controls the slider and knob give: Level and Shape.
//
// Gate source per channel replaces the gate jack:
//   None        no gate. As on the hardware, a channel without a gate continues the
//               group of the channel before it (the group's next segment), or runs
//               on its own as an LFO / portamento / S&H when no group precedes it.
//   Note gate   high while a MIDI key is held.
//   Host clock  a pulse train locked to the host's beat position at the chosen
//               Division (high for the first half of each cycle). Needs a host tempo;
//               it runs on at the tempo while the transport is stopped.
// Six audio outputs (8 V full scale = 1.0) and six modulation outputs.
#pragma once

#include <array>
#include <memory>

#include "lambda/module.h"
#include "lambda/mono_notes.h"

namespace stmlib {
class HysteresisQuantizer2;
}

namespace stages {
class SegmentGenerator;
}

namespace lambda {

class StagesModule : public Module {
 public:
  static constexpr int kNumChannels = 6;
  // Parameters: kDivision, then kParamsPerChannel for each channel in order.
  enum ChannelParam { kType, kLoop, kGate, kLevel, kShape, kParamsPerChannel };
  static constexpr int kDivision = 0;
  static constexpr int kFirstChannelParam = 1;
  static constexpr int kNumParams = kFirstChannelParam + kNumChannels * kParamsPerChannel;
  static int paramIndex(int channel, ChannelParam p) {
    return kFirstChannelParam + channel * kParamsPerChannel + p;
  }

  StagesModule();
  ~StagesModule() override;

  const ModuleInfo& info() const override { return info_; }
  void prepare() override;
  void reset() override;
  void process(const ProcessBlock& block) override;
  const PanelLayout* panelLayout() const override;

 private:
  void configure(const float* v);

  ModuleInfo info_;
  MonoNotes notes_;
  std::array<std::unique_ptr<stages::SegmentGenerator>, kNumChannels> generators_;
  std::unique_ptr<stmlib::HysteresisQuantizer2[]> quantizers_;
  unsigned signature_ = 0;  // the types, loops and gates the generators were configured for
  bool configured_ = false;
  unsigned char previousNoteGate_ = 0;
  unsigned char previousHostGate_ = 0;
  double freePhase_ = 0.0;  // host-tempo phase while the transport is stopped
};

}  // namespace lambda
