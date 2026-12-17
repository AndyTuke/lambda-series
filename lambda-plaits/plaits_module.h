// Adapter: Plaits DSP (upstream plaits::Voice) behind the lambda::Module interface.
//
// Based on Plaits by Emilie Gillet / Mutable Instruments (MIT licence).
// See THIRD_PARTY_LICENSES.md. The display name below is a working title: the
// upstream project asks that derivative works do not reuse the module name.
#pragma once

#include <memory>
#include <vector>

#include "lambda/module.h"
#include "lambda/mono_notes.h"

namespace plaits {
class Voice;
}

namespace lambda {

class PlaitsModule : public Module {
 public:
  enum Param {
    kEngine,
    kHarmonics,
    kTimbre,
    kMorph,
    kTranspose,
    kFmAmount,
    kTimbreAmount,
    kMorphAmount,
    kDecay,
    kLpgColour,
    kNumParams
  };

  PlaitsModule();
  ~PlaitsModule() override;

  const ModuleInfo& info() const override { return info_; }
  void prepare() override;
  void reset() override;
  void process(const ProcessBlock& block) override;
  const PanelLayout* panelLayout() const override;

 private:
  ModuleInfo info_;
  std::unique_ptr<plaits::Voice> voice_;
  std::vector<char> shared_buffer_;

  MonoNotes notes_;  // monophonic, last-note priority
};

}  // namespace lambda
