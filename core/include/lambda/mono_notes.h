// λ-series core: monophonic, last-note-priority note tracking shared by adapters.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

#include "lambda/module.h"

namespace lambda {

class MonoNotes {
 public:
  void reset() {
    numHeld_ = 0;
    note_ = 60.0f;
    gate_ = false;
  }

  // Feed note on/off events in time order. The gate is high while any key is held.
  void handle(const NoteEvent& e) {
    const int key = static_cast<int>(std::lround(e.note));
    if (e.on) {
      if (numHeld_ == kMaxHeld) {  // full: drop the oldest key
        std::copy(held_.begin() + 1, held_.end(), held_.begin());
        --numHeld_;
      }
      held_[numHeld_++] = key;
      note_ = e.note;
    } else {
      for (int i = numHeld_ - 1; i >= 0; --i) {
        if (held_[i] == key) {
          std::copy(held_.begin() + i + 1, held_.begin() + numHeld_, held_.begin() + i);
          --numHeld_;
          break;
        }
      }
      if (numHeld_ > 0) note_ = static_cast<float>(held_[numHeld_ - 1]);
    }
    gate_ = numHeld_ > 0;
  }

  bool gate() const { return gate_; }
  float note() const { return note_; }  // last key pressed (kept after release)

 private:
  static constexpr int kMaxHeld = 32;
  std::array<int, kMaxHeld> held_{};
  int numHeld_ = 0;
  float note_ = 60.0f;
  bool gate_ = false;
};

}  // namespace lambda
