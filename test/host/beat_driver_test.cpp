#include "BeatDriver.h"
#include <cmath>
#include <cstdio>
#include <functional>
#include <initializer_list>
#include <random>
#include <vector>

namespace {

constexpr float kSampleRate = 16000;
constexpr size_t kBlock = 64;
constexpr float kLowpassHz = 350;
constexpr float kBlockSeconds = kBlock / kSampleRate;
constexpr double kTau = 6.283185307179586;

using Signal = std::function<double(double)>;

struct Run {
  std::vector<float> drive;
  std::vector<double> beats;

  float peak(double from, double to) const {
    float result = 0;
    for (size_t i = 0; i < drive.size(); ++i)
      if (i * kBlockSeconds >= from && i * kBlockSeconds < to)
        result = std::fmax(result, drive[i]);
    return result;
  }
};

Run play(double seconds, const Signal &signal) {
  BeatDriver driver(kSampleRate, kBlock, kLowpassHz);
  Run run;
  float previous = 0;
  size_t n = 0;
  const size_t blocks = static_cast<size_t>(seconds / kBlockSeconds);
  for (size_t b = 0; b < blocks; ++b) {
    float samples[kBlock];
    for (float &s : samples)
      s = static_cast<float>(signal(n++ / kSampleRate));
    const float drive = driver.process(samples);
    if (drive > previous + 0.2f)
      run.beats.push_back((b + 1) * kBlockSeconds);
    previous = drive;
    run.drive.push_back(drive);
  }
  return run;
}

double tone(double t, double hz, double rms) {
  return rms * std::sqrt(2.0) * std::sin(kTau * hz * t);
}

double kick(double sinceStart, double rms) {
  return tone(sinceStart, 55, rms) * std::exp(-sinceStart / 0.08);
}

Signal kicks(double period, double rms) {
  return [=](double t) { return kick(std::fmod(t, period), rms); };
}

int failures = 0;

void check(bool ok, const char *what, double measured) {
  std::printf("%s  %s (measured %.3f)\n", ok ? "PASS" : "FAIL", what, measured);
  failures += !ok;
}

void checkKicksDetected(const Run &run, double period, double from, const char *what) {
  size_t expected = 0, matched = 0, extra = 0;
  double worst = 0;
  for (double k = std::ceil(from / period) * period; k < run.drive.size() * kBlockSeconds - 0.1; k += period) {
    ++expected;
    for (double b : run.beats)
      if (b >= k && b < k + 0.04) {
        ++matched;
        worst = std::fmax(worst, b - k);
        break;
      }
  }
  for (double b : run.beats)
    extra += b >= from && std::fmod(b, period) >= 0.04;
  std::printf("      %s: %u/%u kicks, %u extra, worst latency %.0f ms\n", what, unsigned(matched),
              unsigned(expected), unsigned(extra), worst * 1000);
  check(expected > 0 && matched == expected && extra == 0, what, double(matched));
}

} // namespace

int main() {
  for (double hz : {40.0, 50.0, 60.0, 100.0}) {
    const Run run = play(6, [=](double t) { return tone(t, hz, 100); });
    check(run.beats.size() == 1, "sustained bass gives one beat at its start", run.beats.size());
    check(run.peak(2, 6) < 0.01, "sustained bass releases the magnet", run.peak(2, 6));
  }

  for (double bpm : {90.0, 120.0, 175.0})
    checkKicksDetected(play(12, kicks(60 / bpm, 200)), 60 / bpm, 2, "kicks alone");

  checkKicksDetected(play(12, [](double t) { return kicks(0.5, 200)(t) + tone(t, 90, 60); }), 0.5, 2,
                     "kicks over sustained bass");

  const Run reference = play(12, kicks(0.5, 60));
  for (double rms : {30.0, 400.0, 4000.0}) {
    const Run run = play(12, kicks(0.5, rms));
    check(run.beats.size() == reference.beats.size(), "same beats at any volume", run.beats.size());
    double shift = 0, strength = 0;
    for (size_t i = 0; i < run.beats.size() && i < reference.beats.size(); ++i) {
      const double r = reference.beats[i], b = run.beats[i];
      shift = std::fmax(shift, std::fabs(b - r));
      strength = std::fmax(strength, std::fabs(run.peak(b, b + 0.1) - reference.peak(r, r + 0.1)));
    }
    check(shift < 1.5 * kBlockSeconds, "same timing at any volume, within one block", shift);
    check(strength < 0.02, "same pulse strength at any volume", strength);
  }

  const Run fallen = play(24, [](double t) { return kicks(0.5, t < 8 ? 400 : 40)(t); });
  checkKicksDetected(fallen, 0.5, 16, "recovers after a tenfold volume drop");

  const float silent = play(4, [](double) { return 0.0; }).peak(0, 4);
  check(silent == 0, "digital silence is still", silent);

  std::mt19937 rng(1);
  std::normal_distribution<double> gauss;
  const Run room = play(30, [&](double) { return 20 * gauss(rng); });
  check(room.peak(0, 30) == 0, "quiet room noise is still", room.peak(0, 30));

  const Run rumble = play(60, [&](double) { return 1000 * gauss(rng); });
  check(rumble.beats.size() <= 6, "loud steady noise rarely triggers", rumble.beats.size());

  const Run treble = play(12, [](double t) { return tone(std::fmod(t, 0.5), 5000, 1000) * (std::fmod(t, 0.5) < 0.05); });
  check(treble.peak(1, 12) == 0, "hi-hat bursts are ignored", treble.peak(1, 12));

  return failures != 0;
}
