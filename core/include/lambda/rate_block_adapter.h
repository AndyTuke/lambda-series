// λ-series core: runs a Module at its native rate and block size, and presents
// it to the host at the host's rate and block size.
//
// - Re-blocks: the module is always called with blocks of info().nativeBlockSize.
// - Resamples: windowed-sinc, band-limited to the lower of the two Nyquists.
//   When the host rate equals the native rate the audio passes straight through.
// - Places note events sample-accurately (to the nearest native sample).
// - Passes the host transport on, with the beat position moved to the start of each
//   native block (extrapolated from the host block's tempo).
// - Real-time safe once prepare() has been called: no allocation, locks or I/O.
//
// Limits (first version):
// - Audio inputs are not supported yet. They arrive with the first effect module.
// - Parameter values and the pitch wheel are taken once per host block and held for it.
// - Notes must be sorted by sampleOffset within a host block.
#pragma once

#include <cstdint>
#include <vector>

#include "lambda/module.h"

namespace lambda {

class RateBlockAdapter {
 public:
  // The module must outlive the adapter and must already have been prepared.
  explicit RateBlockAdapter(Module& module);

  // Not real-time safe. Call again if the host sample rate changes.
  void prepare(double hostSampleRate);
  void reset();

  // Delay the host should compensate for, in host samples.
  int latencySamples() const { return latency_; }

  // block.numSamples is at the host rate and may be any size. audioOut must
  // hold one buffer per host output channel; extra channels are silenced.
  void process(const ProcessBlock& block);

 private:
  struct PendingNote {
    double nativeTime;  // absolute, in native samples
    NoteEvent event;
  };

  static constexpr int kRingSize = 4096;  // native samples per channel
  static constexpr int kKernelHalfWidth = 16;
  static constexpr int kPhases = 512;
  static constexpr int kMaxPendingNotes = 1024;

  void buildKernel();
  void renderNativeBlock(const float* params, float pitchBend);
  float& ringAt(int channel, int64_t index) {
    return ring_[channel * kRingSize + static_cast<int>(index & (kRingSize - 1))];
  }

  Module& module_;
  double hostRate_ = 48000.0;
  double nativeRate_ = 48000.0;
  double ratio_ = 1.0;  // native samples per host sample
  bool bypass_ = true;
  int latency_ = 0;
  int numOut_ = 0;
  int nativeBlock_ = 12;
  int noteDelay_ = 13;  // native samples

  int halfWidth_ = kKernelHalfWidth;  // in native samples, widened when downsampling
  std::vector<float> kernel_;         // (kPhases + 1) rows of 2 * halfWidth_ taps
  std::vector<float> coef_;           // taps for the current output sample

  std::vector<float> ring_;  // numOut_ * kRingSize
  int64_t produced_ = 0;     // native samples rendered so far
  double position_ = 0.0;    // read position, in native samples
  int64_t hostSamples_ = 0;  // host samples consumed so far

  std::vector<float> scratch_;       // numOut_ * nativeBlock_
  std::vector<float*> scratchPtrs_;  // numOut_
  std::vector<NoteEvent> nativeNotes_;
  std::vector<PendingNote> pending_;
  Transport blockTransport_;           // of the host block being processed
  double blockHostStartSeconds_ = 0.0;  // its start, in host time since reset
  std::vector<float> lastModOut_;
};

}  // namespace lambda
