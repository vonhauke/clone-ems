#include "monza/noise.h"

#include <algorithm>
#include <cmath>

namespace monza {

void Noise::prepare(double fs, uint64_t seed) {
  s_ = seed * 0x9E3779B97F4A7C15ull + 0x1234567ull;
  if (s_ == 0) s_ = 1;
  // 3 Vpp read as +-3 sigma => sigma = 0.5 V over kBandwidthHz; the white source is scaled so the
  // power density is independent of the host rate.
  const double sigma0 = kVppAtCentre / 6.0;
  sigma_ = static_cast<float>(sigma0 * std::sqrt((0.5 * fs) / kBandwidthHz));
  lp_.setCutoff(kToneCornerHz, fs);
  reset();
}

void Noise::reset() { lp_.reset(); }

void Noise::setColour(float knob) {
  const float p = std::clamp(knob / 10.0f, 0.0f, 1.0f);
  wLow_ = std::min(1.0f, 2.0f * (1.0f - p));
  wHigh_ = std::min(1.0f, 2.0f * p);
}

float Noise::white() {
  // Sum of 12 uniforms -> approximately Gaussian, unit variance (tails cut at 6 sigma).
  float acc = -6.0f;
  for (int i = 0; i < 12; ++i) {
    s_ ^= s_ << 13; s_ ^= s_ >> 7; s_ ^= s_ << 17;
    acc += static_cast<float>(s_ >> 40) * (1.0f / 16777216.0f);
  }
  return acc;
}

float Noise::process() {
  const float x = white() * sigma_;
  const float lo = lp_.process(x);
  return wLow_ * lo + wHigh_ * (x - lo);
}

}  // namespace monza
