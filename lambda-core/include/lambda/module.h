// λ-series core: the interface every module adapter implements.
//
// This is deliberately small and JUCE-free. The plugin shell builds its host
// parameters, audio buses and MIDI handling from ModuleInfo, and calls process()
// at the module's native rate through a rate/block adapter (added in a later step).
#pragma once

#include <string>
#include <vector>

#include "lambda/panel_layout.h"

namespace lambda {

enum class ParamKind { Continuous, Choice, Toggle };

struct ParamInfo {
  // Stable identifier used for host automation. Never rename once released.
  std::string id;
  std::string name;
  ParamKind kind = ParamKind::Continuous;
  float minValue = 0.0f;
  float maxValue = 1.0f;
  float defaultValue = 0.0f;
  // Choice only: display names, one per value (values are 0..N-1).
  std::vector<std::string> choices;
  // True where the hardware has a CV input for this control, so the plugin
  // exposes it as a host modulation target.
  bool modulatable = true;
};

struct AudioPortInfo {
  std::string id;
  std::string name;
  int channels = 1;
  bool isInput = false;
  // Output ports only: whether the host enables this output at first. Optional
  // extra outputs (like an aux out) set this false.
  bool defaultEnabled = true;
};

struct ModOutputInfo {
  std::string id;
  std::string name;
  bool bipolar = false;  // informational: the output can go negative
};

struct ModuleInfo {
  std::string id;    // short, stable, lowercase
  std::string name;  // display name (must be an original product name)
  // The rate and block size the module's DSP is built for. The plugin shell
  // resamples and re-blocks between the host and these values.
  double nativeSampleRate = 48000.0;
  int nativeBlockSize = 12;
  // True if MIDI notes drive pitch and gate (the V/oct and gate inputs).
  bool acceptsNotes = false;
  std::vector<ParamInfo> params;
  std::vector<AudioPortInfo> audioPorts;
  std::vector<ModOutputInfo> modOutputs;
};

struct NoteEvent {
  int sampleOffset = 0;   // within the block
  bool on = false;        // true: note on, false: note off
  float note = 0.0f;      // MIDI note number, fractional for pitch bend
  float velocity = 1.0f;  // 0..1
};

// What the host says about tempo and position. Modules that sync use it; others ignore it.
struct Transport {
  bool valid = false;     // the host gave a tempo
  bool playing = false;
  bool ppqValid = false;  // the host gave a beat position
  double bpm = 120.0;
  // Position in quarter notes at the first sample of the block. A module that is
  // handed native blocks (see RateBlockAdapter) gets it at the start of that block.
  double ppqStart = 0.0;
};

// One block of work, always at the module's native sample rate.
struct ProcessBlock {
  const float* const* audioIn = nullptr;
  int numAudioIn = 0;
  float* const* audioOut = nullptr;
  int numAudioOut = 0;
  int numSamples = 0;
  // One value per ParamInfo, in plain units, already including host modulation.
  const float* paramValues = nullptr;
  const NoteEvent* notes = nullptr;
  int numNotes = 0;
  Transport transport;
  // Pitch wheel in semitones (already scaled by the bend range), held for the block.
  float pitchBendSemitones = 0.0f;
  // One value per ModOutputInfo, written by the module (last value of the block),
  // always signed -1..1 (a unipolar output just stays within 0..1).
  float* modOutputs = nullptr;
};

class Module {
 public:
  virtual ~Module() = default;

  virtual const ModuleInfo& info() const = 0;
  virtual void prepare() = 0;  // allocate and initialise; not real-time safe
  virtual void reset() = 0;
  virtual void process(const ProcessBlock& block) = 0;  // real-time safe

  // Where the controls sit on the hardware panel; null if the module has no panel layout
  // (the plugin then shows a generic editor).
  virtual const PanelLayout* panelLayout() const { return nullptr; }
};

}  // namespace lambda
