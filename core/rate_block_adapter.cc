#include "lambda/rate_block_adapter.h"

#include <algorithm>
#include <cmath>

namespace lambda {

namespace {
constexpr double kPi = 3.14159265358979323846;

double sinc(double u) {
  if (std::fabs(u) < 1e-9) return 1.0;
  return std::sin(kPi * u) / (kPi * u);
}
}  // namespace

RateBlockAdapter::RateBlockAdapter(Module& module) : module_(module) {}

void RateBlockAdapter::prepare(double hostSampleRate) {
  const ModuleInfo& info = module_.info();
  hostRate_ = hostSampleRate;
  nativeRate_ = info.nativeSampleRate;
  nativeBlock_ = std::max(1, info.nativeBlockSize);
  ratio_ = nativeRate_ / hostRate_;
  bypass_ = std::fabs(hostRate_ - nativeRate_) < 1e-6;

  numOut_ = 0;
  for (const auto& port : info.audioPorts) {
    if (!port.isInput) numOut_ += port.channels;
  }

  ring_.assign(static_cast<size_t>(numOut_) * kRingSize, 0.0f);
  scratch_.assign(static_cast<size_t>(numOut_) * nativeBlock_, 0.0f);
  scratchPtrs_.assign(numOut_, nullptr);
  for (int c = 0; c < numOut_; ++c) scratchPtrs_[c] = scratch_.data() + c * nativeBlock_;
  nativeNotes_.clear();
  nativeNotes_.reserve(kMaxPendingNotes);
  pending_.clear();
  pending_.reserve(kMaxPendingNotes);
  lastModOut_.assign(info.modOutputs.size(), 0.0f);

  // The module is rendered a little ahead of the host's read position. Notes are
  // delayed by one native block (plus one) so they are always queued before their
  // native block is rendered. That keeps the audio identical whatever block size
  // the host uses, at a cost of well under a millisecond of latency.
  noteDelay_ = nativeBlock_ + 1;

  if (bypass_) {
    halfWidth_ = 0;
    kernel_.clear();
    coef_.clear();
    latency_ = noteDelay_;
  } else {
    buildKernel();
    latency_ = static_cast<int>(std::lround((halfWidth_ + noteDelay_) / ratio_));
  }
  reset();
}

void RateBlockAdapter::reset() {
  std::fill(ring_.begin(), ring_.end(), 0.0f);
  std::fill(lastModOut_.begin(), lastModOut_.end(), 0.0f);
  pending_.clear();
  produced_ = 0;
  hostSamples_ = 0;
  position_ = bypass_ ? 0.0 : -static_cast<double>(halfWidth_);
  module_.reset();
}

void RateBlockAdapter::buildKernel() {
  // Cutoff relative to the native Nyquist: 1 when upsampling, lower when the
  // host rate is below the native rate (so nothing above the host Nyquist aliases).
  const double fc = std::min(1.0, hostRate_ / nativeRate_);
  halfWidth_ = static_cast<int>(std::ceil(kKernelHalfWidth / fc));
  const int taps = 2 * halfWidth_;
  kernel_.assign(static_cast<size_t>(kPhases + 1) * taps, 0.0f);
  coef_.assign(taps, 0.0f);

  for (int j = 0; j <= kPhases; ++j) {
    const double frac = static_cast<double>(j) / kPhases;
    double sum = 0.0;
    std::vector<double> row(taps);
    for (int i = 0; i < taps; ++i) {
      const double x = frac + halfWidth_ - 1 - i;  // distance from the read position
      const double t = x / halfWidth_;             // -1..1 across the window
      const double w = 0.42 + 0.5 * std::cos(kPi * t) + 0.08 * std::cos(2.0 * kPi * t);
      row[i] = fc * sinc(fc * x) * w;
      sum += row[i];
    }
    for (int i = 0; i < taps; ++i) {
      kernel_[static_cast<size_t>(j) * taps + i] = static_cast<float>(row[i] / sum);
    }
  }
}

void RateBlockAdapter::renderNativeBlock(const float* params, float pitchBend) {
  const int64_t start = produced_;
  const int64_t end = start + nativeBlock_;

  nativeNotes_.clear();
  size_t used = 0;
  while (used < pending_.size() && pending_[used].nativeTime < static_cast<double>(end)) {
    NoteEvent e = pending_[used].event;
    const double offset = pending_[used].nativeTime - static_cast<double>(start);
    e.sampleOffset = std::clamp(static_cast<int>(offset), 0, nativeBlock_ - 1);
    nativeNotes_.push_back(e);
    ++used;
  }
  if (used > 0) pending_.erase(pending_.begin(), pending_.begin() + used);

  ProcessBlock nb;
  nb.audioOut = scratchPtrs_.data();
  nb.numAudioOut = numOut_;
  nb.numSamples = nativeBlock_;
  nb.paramValues = params;
  nb.pitchBendSemitones = pitchBend;
  // Beat position at the start of this native block. Native time n maps to host
  // time n / nativeRate; the host's own delay compensation lines the output up.
  nb.transport = blockTransport_;
  if (blockTransport_.valid && blockTransport_.ppqValid) {
    const double startSeconds = static_cast<double>(start) / nativeRate_;
    nb.transport.ppqStart = blockTransport_.ppqStart +
                            (startSeconds - blockHostStartSeconds_) * blockTransport_.bpm / 60.0;
  }
  nb.notes = nativeNotes_.data();
  nb.numNotes = static_cast<int>(nativeNotes_.size());
  nb.modOutputs = lastModOut_.empty() ? nullptr : lastModOut_.data();
  module_.process(nb);

  for (int c = 0; c < numOut_; ++c) {
    for (int i = 0; i < nativeBlock_; ++i) ringAt(c, start + i) = scratchPtrs_[c][i];
  }
  produced_ = end;
}

void RateBlockAdapter::process(const ProcessBlock& block) {
  blockTransport_ = block.transport;
  blockHostStartSeconds_ = static_cast<double>(hostSamples_) / hostRate_;
  // Queue this block's notes against the native timeline.
  for (int i = 0; i < block.numNotes; ++i) {
    if (pending_.size() >= static_cast<size_t>(kMaxPendingNotes)) break;  // drop, never allocate
    const double hostTime = static_cast<double>(hostSamples_ + block.notes[i].sampleOffset);
    pending_.push_back({hostTime * ratio_ + noteDelay_, block.notes[i]});
  }

  const int channels = std::min(numOut_, block.numAudioOut);
  const int taps = 2 * halfWidth_;

  for (int n = 0; n < block.numSamples; ++n) {
    const int64_t base = static_cast<int64_t>(std::floor(position_));
    const int64_t lastNeeded = bypass_ ? base : base + halfWidth_;
    while (produced_ <= lastNeeded) renderNativeBlock(block.paramValues, block.pitchBendSemitones);

    if (bypass_) {
      for (int c = 0; c < channels; ++c) block.audioOut[c][n] = ringAt(c, base);
    } else {
      const double f = (position_ - static_cast<double>(base)) * kPhases;
      const int j = std::min(static_cast<int>(f), kPhases - 1);
      const float w = static_cast<float>(f - j);
      const float* k0 = kernel_.data() + static_cast<size_t>(j) * taps;
      const float* k1 = k0 + taps;
      for (int t = 0; t < taps; ++t) coef_[t] = k0[t] + (k1[t] - k0[t]) * w;

      const int64_t first = base - halfWidth_ + 1;
      for (int c = 0; c < channels; ++c) {
        float acc = 0.0f;
        for (int t = 0; t < taps; ++t) acc += coef_[t] * ringAt(c, first + t);
        block.audioOut[c][n] = acc;
      }
    }
    position_ += ratio_;
  }

  for (int c = channels; c < block.numAudioOut; ++c) {
    std::fill(block.audioOut[c], block.audioOut[c] + block.numSamples, 0.0f);
  }
  hostSamples_ += block.numSamples;

  if (block.modOutputs && !lastModOut_.empty()) {
    std::copy(lastModOut_.begin(), lastModOut_.end(), block.modOutputs);
  }
}

}  // namespace lambda
