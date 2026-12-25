#ifndef BEAT_DRIVER_H
#define BEAT_DRIVER_H

#include "Biquad.h"
#include <stddef.h>

// Turns microphone audio into magnet pulses: one pull and release per bass onset.
class BeatDriver {
public:
  BeatDriver(float sampleRate, size_t blockSize, float lowpassHz);

  // Consumes one block of samples and returns the magnet drive in [0, 1].
  float process(const float *samples);

  // RMS of the recent bass signal, in the units of the input samples.
  float level() const { return level_; }

  // Recent average of level(); a beat is a rise well above it.
  float baseline() const { return baseline_; }

private:
  // 7 blocks of 4 ms cover a full cycle of a 40 Hz tone, so steady bass reads as a steady level.
  static constexpr size_t kWindowBlocks = 7;

  Biquad lowpass_;
  size_t blockSize_;
  float energies_[kWindowBlocks] = {};
  size_t nextEnergy_ = 0;

  float baselineRate_;
  float referenceDecay_;
  float releaseDecay_;
  int holdBlocks_;
  int refractoryBlocks_;

  float level_ = 0;
  float baseline_ = 0;
  float reference_ = 0;
  float drive_ = 0;
  bool armed_ = true;
  int blocksSinceBeat_;

  float bassEnergy(const float *samples);
  bool detectBeat();
};

#endif // BEAT_DRIVER_H
