// λ-series core: note-length divisions for locking modules to the host's tempo.
//
// A division is the length of one cycle in quarter-note beats. Modules that sync
// work from the host beat position (Transport::ppqStart), not from a measured
// rate, so they stay locked through loops, jumps and tempo changes.
#pragma once

#include <cmath>
#include <string>
#include <vector>

namespace lambda {

struct SyncDivision {
  const char* name;
  double beats;  // quarter notes per cycle
};

// Bars assume 4/4. T = triplet, D = dotted. "Free" running is a separate clock source.
inline const std::vector<SyncDivision>& syncDivisions() {
  static const std::vector<SyncDivision> kDivisions = {
      {"8 bars", 32.0},  {"4 bars", 16.0},  {"2 bars", 8.0},
      {"1 bar", 4.0},     {"1/2", 2.0},      {"1/4", 1.0},      {"1/8", 0.5},
      {"1/16", 0.25},     {"1/32", 0.125},   {"1/2T", 4.0 / 3}, {"1/4T", 2.0 / 3},
      {"1/8T", 1.0 / 3},  {"1/16T", 1.0 / 6}, {"1/32T", 1.0 / 12}, {"1/2D", 3.0},
      {"1/4D", 1.5},      {"1/8D", 0.75},    {"1/16D", 0.375}};
  return kDivisions;
}

inline std::vector<std::string> syncDivisionNames() {
  std::vector<std::string> names;
  for (const auto& d : syncDivisions()) names.emplace_back(d.name);
  return names;
}

// Beats per cycle for a Choice parameter value (the index into syncDivisions()).
inline double syncBeats(float choiceValue) {
  const auto& d = syncDivisions();
  int i = static_cast<int>(std::lround(choiceValue));
  i = i < 0 ? 0 : (i >= static_cast<int>(d.size()) ? static_cast<int>(d.size()) - 1 : i);
  return d[static_cast<size_t>(i)].beats;
}

}  // namespace lambda
