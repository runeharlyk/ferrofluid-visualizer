#include "BeatDriver.h"
#include "BiquadFilterTypes.h"
#include <math.h>

namespace {

// Quietest bass treated as music, in 16-bit sample units. Raise it if the fluid twitches in a silent room.
constexpr float kMinLevel = 10.0f;
// How far the level must exceed its recent average to count as a beat.
constexpr float kRiseRatio = 1.5f;
// The level must fall below this multiple of its average before another beat can count,
// otherwise ripple on a held note retriggers.
constexpr float kRearmRatio = 1.2f;
// Beats weaker than this fraction of the recent loudest level are ignored.
constexpr float kMinRelativeLevel = 0.15f;
// Weakest pull given to a detected beat.
constexpr float kMinPull = 0.5f;

constexpr float kBaselineSeconds = 0.5f;
constexpr float kReferenceSeconds = 5.0f;
constexpr float kHoldSeconds = 0.08f;
constexpr float kReleaseSeconds = 0.06f;
// Also keeps the magnet's own thump from triggering the next beat.
constexpr float kRefractorySeconds = 0.2f;

} // namespace

BeatDriver::BeatDriver(float sampleRate, size_t blockSize, float lowpassHz)
    : blockSize_(blockSize) {
  BiquadInit(&lowpass_);
  BiquadLowpass(&lowpass_, 0.707f, lowpassHz, sampleRate);

  const float blockSeconds = blockSize / sampleRate;
  baselineRate_ = 1.0f - expf(-blockSeconds / kBaselineSeconds);
  referenceDecay_ = expf(-blockSeconds / kReferenceSeconds);
  releaseDecay_ = expf(-blockSeconds / kReleaseSeconds);
  holdBlocks_ = lroundf(kHoldSeconds / blockSeconds);
  refractoryBlocks_ = lroundf(kRefractorySeconds / blockSeconds);
  blocksSinceBeat_ = refractoryBlocks_;
}

float BeatDriver::process(const float *samples) {
  energies_[nextEnergy_] = bassEnergy(samples);
  nextEnergy_ = (nextEnergy_ + 1) % kWindowBlocks;

  float energy = 0;
  for (float e : energies_)
    energy += e;
  level_ = sqrtf(energy / kWindowBlocks);
  reference_ = fmaxf(level_, reference_ * referenceDecay_);

  if (detectBeat())
    blocksSinceBeat_ = 0;
  else if (blocksSinceBeat_ < refractoryBlocks_)
    ++blocksSinceBeat_;

  baseline_ += baselineRate_ * (level_ - baseline_);

  if (blocksSinceBeat_ < holdBlocks_)
    drive_ = fmaxf(drive_, fmaxf(kMinPull, level_ / reference_));
  else
    drive_ *= releaseDecay_;

  return drive_;
}

float BeatDriver::bassEnergy(const float *samples) {
  float sum = 0;
  for (size_t i = 0; i < blockSize_; ++i) {
    const float bass = BiquadUpdate(&lowpass_, samples[i]);
    sum += bass * bass;
  }
  return sum / blockSize_;
}

bool BeatDriver::detectBeat() {
  if (level_ < kRearmRatio * baseline_)
    armed_ = true;

  const bool above = level_ > kMinLevel && level_ > kRiseRatio * baseline_ &&
                     level_ > kMinRelativeLevel * reference_;
  if (!armed_ || !above)
    return false;

  armed_ = false;
  return blocksSinceBeat_ >= refractoryBlocks_;
}
