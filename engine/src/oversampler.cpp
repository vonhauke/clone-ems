#include "monza/oversampler.h"

#include <cmath>

#include "monza/util.h"

namespace monza {

namespace {
double besselI0(double x) {
  double sum = 1.0, term = 1.0;
  for (int k = 1; k < 40; ++k) {
    term *= (x / (2.0 * k)) * (x / (2.0 * k));
    sum += term;
  }
  return sum;
}
}  // namespace

Oversampler4::Oversampler4() {
  const double fc = 0.5 / kFactor * 0.9;  // cutoff at 0.45 x host rate (normalised to core rate)
  const double beta = 8.0;
  const double m = kTaps - 1;
  double sum = 0.0;
  for (int i = 0; i < kTaps; ++i) {
    const double t = i - m / 2.0;
    const double sinc = t == 0.0 ? 2.0 * fc : std::sin(2.0 * kPi * fc * t) / (kPi * t);
    const double r = 2.0 * i / m - 1.0;
    const double w = besselI0(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / besselI0(beta);
    h_[i] = static_cast<float>(sinc * w);
    sum += sinc * w;
  }
  for (float& v : h_) v = static_cast<float>(v / sum);
}

void Oversampler4::reset() {
  for (float& v : upHist_) v = 0.0f;
  for (float& v : dnHist_) v = 0.0f;
  upPos_ = dnPos_ = 0;
}

void Oversampler4::upsample(float x, float* out4) {
  // History stored twice so a contiguous window is always available.
  upPos_ = (upPos_ + kTapsPerPhase - 1) % kTapsPerPhase;
  upHist_[upPos_] = upHist_[upPos_ + kTapsPerPhase] = x;
  const float* hx = upHist_ + upPos_;  // hx[j] = x[n - j]
  for (int p = 0; p < kFactor; ++p) {
    float acc = 0.0f;
    for (int j = 0; j < kTapsPerPhase; ++j) acc += h_[p + kFactor * j] * hx[j];
    out4[p] = acc * kFactor;
  }
}

float Oversampler4::downsample(const float* in4) {
  for (int p = 0; p < kFactor; ++p) {
    dnPos_ = (dnPos_ + kTaps - 1) % kTaps;
    dnHist_[dnPos_] = dnHist_[dnPos_ + kTaps] = in4[p];
  }
  const float* hx = dnHist_ + dnPos_;  // hx[i] = u[m - i]
  float acc = 0.0f;
  for (int i = 0; i < kTaps; ++i) acc += h_[i] * hx[i];
  return acc;
}

}  // namespace monza
