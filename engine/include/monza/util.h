#pragma once
// Small DSP helpers shared by the engine. No JUCE.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace monza {

constexpr double kPi = 3.14159265358979323846;

// Smooth limiter: linear up to kneeFrac*limit, tanh shoulder above, asymptote at the limit.
// posLim > 0, negLim < 0 (rails are asymmetric: +12 V / -9 V).
inline float softClip(float x, float posLim, float negLim, float kneeFrac = 0.8f) {
  if (x >= 0.0f) {
    const float k = kneeFrac * posLim;
    if (x <= k) return x;
    const float r = posLim - k;
    return k + r * std::tanh((x - k) / r);
  }
  const float lim = -negLim;
  const float k = kneeFrac * lim;
  const float ax = -x;
  if (ax <= k) return x;
  const float r = lim - k;
  return -(k + r * std::tanh((ax - k) / r));
}

// Audio-taper ("log") pot: travel 0..1 -> wiper fraction; 10 % at mid travel.
inline double logTaper(double travel) {
  travel = std::clamp(travel, 0.0, 1.0);
  return (std::pow(81.0, travel) - 1.0) / 80.0;
}

// Output resistance seen at the wiper of a pot fed from a stage with driveOhms output resistance.
inline double potOutputResistance(double potOhms, double wiper, double driveOhms) {
  return driveOhms + potOhms * wiper * (1.0 - wiper);
}

inline double dbToGain(double db) { return std::pow(10.0, db / 20.0); }
inline double gainToDb(double g) { return 20.0 * std::log10(std::max(g, 1e-12)); }

// Smooth minimum of (a, b) with softness k (same units as a, b).
inline double softMin(double a, double b, double k) {
  const double m = std::min(a, b);
  return m - k * std::log(std::exp((m - a) / k) + std::exp((m - b) / k));
}

// One-pole lowpass, topology-preserving transform (stable under fast cutoff changes).
struct OnePoleLP {
  float g = 0.0f, s = 0.0f;
  void setCutoff(double fc, double fs) {
    const double w = std::tan(kPi * std::min(fc, 0.49 * fs) / fs);
    g = static_cast<float>(w / (1.0 + w));
  }
  float process(float x) {
    const float v = (x - s) * g;
    const float y = v + s;
    s = y + v;
    return y;
  }
  void reset(float v = 0.0f) { s = v; }
};

// First-order highpass (AC coupling capacitor).
struct OnePoleHP {
  OnePoleLP lp;
  void setCutoff(double fc, double fs) { lp.setCutoff(fc, fs); }
  float process(float x) { return x - lp.process(x); }
  void reset() { lp.reset(); }
};

// Exponential parameter smoother.
struct Smoother {
  float a = 1.0f, y = 0.0f;
  void setTime(double seconds, double updatesPerSecond) {
    a = seconds <= 0.0 ? 1.0f : static_cast<float>(1.0 - std::exp(-1.0 / (seconds * updatesPerSecond)));
  }
  void reset(float v) { y = v; }
  float next(float target) { y += a * (target - y); return y; }
};

}  // namespace monza
