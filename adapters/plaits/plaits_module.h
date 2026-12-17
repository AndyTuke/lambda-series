// Adapter: Plaits DSP (upstream plaits::Voice) behind the lambda::Module interface.
//
// Based on Plaits by Emilie Gillet / Mutable Instruments (MIT licence).
// See THIRD_PARTY_LICENSES.md. The display name below is a working title: the
// upstream project asks that derivative works do not reuse the module name.
#pragma once

#include <array>
#include <memory>
#include <vector>

#include "lambda/module.h"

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

 private:
  static constexpr int kMaxHeldNotes = 32;

  void handleNote(const NoteEvent& e);

  ModuleInfo info_;
  std::unique_ptr<plaits::Voice> voice_;
  std::vector<char> shared_buffer_;

  // Monophonic, last-note priority.
  std::array<int, kMaxHeldNotes> held_{};
  int num_held_ = 0;
  float note_ = 60.0f;
  bool gate_ = false;
};

}  // namespace lambda
