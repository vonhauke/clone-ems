#include "monza/filter.h"

#include <algorithm>
#include <cmath>

#include "monza/matrix.h"

namespace monza {

void Filter::prepare(double fs) {
  fs_ = fs;
  T_ = 1.0 / fs;
  zA_ = std::exp(-2.0 * kPi * kCouplingHz / fs);
  slewA_ = 1.0 - std::exp(-1.0 / (kSlewSec * fs));
  reset();
}

void Filter::reset() {
  for (int i = 0; i < 4; ++i) { v_[i] = 0.0; fPrev_[i] = 0.0; }
  havePrev_ = false;
  z_ = 0.0;
  slewPrimed_ = false;
  octInc_ = 0.0;
  rng_ = 0x2545F491u;
}

void Filter::setTolerance(const Tolerance& t) {
  const uint64_t b = tolkey::kFilter;
  dialSlope_ = t.scale(b + 0, 0.02);   // frequency pot law
  trim_ = t.offset(b + 1, 0.01);       // PR6 residual, octaves
  sens_ = t.scale(b + 2, 0.01);        // CV sensitivity
  kScale_ = t.scale(b + 3, 0.05);      // Vp of the JFET Q26: moves the onset of oscillation
  gain_ = t.scale(b + 4, 0.05);        // output amplifier
  offset_ = t.offset(b + 5, 2e-3);     // input pair offset (volts at the pair)
}

void Filter::setControls(float frequency, float response, bool slew, int nCore) {
  slew_ = slew;
  const double f = std::clamp<double>(frequency, 0.0, 10.0);
  const double target = kOctPerDivision * dialSlope_ * (f - 5.0) + trim_;
  if (nCore <= 0) { octNow_ = target; octInc_ = 0.0; }
  else octInc_ = (target - octNow_) / nCore;
  const double r = std::clamp<double>(response, 0.0, 10.0);
  kf_ = 0.5 + kThresholdK * kScale_ * r / 5.0;
}

void Filter::deriv(const double v[4], double u, double y, double out[4]) const {
  const double a = i0_ / (2.0 * kCapF);
  const double g2 = 2.0 * kEta * kVt;
  const double t0 = std::tanh((u - kf_ * y) / (2.0 * kVt));
  const double t1 = std::tanh((v[1] - v[0]) / g2);
  const double t2 = std::tanh((v[2] - v[1]) / g2);
  const double t3 = std::tanh((v[3] - v[2]) / g2);
  const double t4 = std::tanh(v[3] / (3.0 * g2));
  out[0] = a * (t0 + t1);
  out[1] = a * (t2 - t1);
  out[2] = a * (t3 - t2);
  out[3] = a * (-t4 - t3);
}

float Filter::process(float inColumnVolts, float cvColumnVolts) {
  // Frequency: knob + CV through the expo converter, optionally smoothed by C31.
  octNow_ += octInc_;
  const double oct = octNow_ + cvColumnVolts / (kPinReference * kSensitivity) * sens_;
  if (!slewPrimed_ || !slew_) { octSlewed_ = oct; slewPrimed_ = true; }
  else octSlewed_ += slewA_ * (oct - octSlewed_);
  // Keep the ladder below ~0.2 fs and above ~0.5 Hz.
  const double maxOct = std::log2(0.2 * fs_ / kRefHz);
  const double o = std::clamp(octSlewed_, -9.0, maxOct);
  i0_ = kI0Ref * std::exp2(o);
  lastHz_ = kRefHz * std::exp2(o);

  // Input at the pair, plus a little noise so that oscillation can start from rest.
  rng_ = rng_ * 1664525u + 1013904223u;
  const double noise = kNoiseVolts * (static_cast<double>(rng_ >> 8) / 8388608.0 - 1.0);
  const double u = kInputDivider * inColumnVolts + offset_ + noise;

  if (!havePrev_) { deriv(v_, u, v_[3] - z_, fPrev_); havePrev_ = true; }

  // Trapezoidal step: x = v + T/2 (f(v) + f(x)), solved by Newton-Raphson.
  const double a = i0_ / (2.0 * kCapF);
  const double h = 0.5 * T_ * a;
  const double g2 = 2.0 * kEta * kVt;
  double x[4] = {v_[0], v_[1], v_[2], v_[3]};
  double fx[4];
  int it = 0;
  bool converged = false;
  for (; it < 8; ++it) {
    const double y = x[3] - z_;
    const double t0 = std::tanh((u - kf_ * y) / (2.0 * kVt));
    const double t1 = std::tanh((x[1] - x[0]) / g2);
    const double t2 = std::tanh((x[2] - x[1]) / g2);
    const double t3 = std::tanh((x[3] - x[2]) / g2);
    const double t4 = std::tanh(x[3] / (3.0 * g2));
    fx[0] = a * (t0 + t1);
    fx[1] = a * (t2 - t1);
    fx[2] = a * (t3 - t2);
    fx[3] = a * (-t4 - t3);
    double F[4];
    for (int i = 0; i < 4; ++i) F[i] = x[i] - v_[i] - 0.5 * T_ * (fPrev_[i] + fx[i]);
    // Jacobian of F: I - T/2 df/dx (df/dx scaled by a).
    const double s0 = (1.0 - t0 * t0) / (2.0 * kVt);
    const double s1 = (1.0 - t1 * t1) / g2;
    const double s2 = (1.0 - t2 * t2) / g2;
    const double s3 = (1.0 - t3 * t3) / g2;
    const double s4 = (1.0 - t4 * t4) / (3.0 * g2);
    double A[4][5] = {
        {1.0 + h * s1, -h * s1, 0.0, h * kf_ * s0, -F[0]},
        {-h * s1, 1.0 + h * (s1 + s2), -h * s2, 0.0, -F[1]},
        {0.0, -h * s2, 1.0 + h * (s2 + s3), -h * s3, -F[2]},
        {0.0, 0.0, -h * s3, 1.0 + h * (s3 + s4), -F[3]}};
    // Gaussian elimination (the matrix is diagonally dominant apart from the corner term).
    for (int c = 0; c < 3; ++c) {
      for (int r = c + 1; r < 4; ++r) {
        if (A[r][c] == 0.0) continue;
        const double m = A[r][c] / A[c][c];
        for (int k = c; k < 5; ++k) A[r][k] -= m * A[c][k];
      }
    }
    double d[4];
    double maxStep = 0.0;
    for (int r = 3; r >= 0; --r) {
      double s = A[r][4];
      for (int k = r + 1; k < 4; ++k) s -= A[r][k] * d[k];
      d[r] = s / A[r][r];
    }
    for (int i = 0; i < 4; ++i) { x[i] += d[i]; maxStep = std::max(maxStep, std::abs(d[i])); }
    if (maxStep < 1e-9) { ++it; converged = true; break; }
  }
  iters_ = converged ? it : 99;
  for (int i = 0; i < 4; ++i) {
    if (!std::isfinite(x[i])) { reset(); return 0.0f; }
    v_[i] = x[i];
  }
  deriv(v_, u, v_[3] - z_, fPrev_);
  const double y = v_[3] - z_;
  z_ = zA_ * z_ + (1.0 - zA_) * v_[3];
  return static_cast<float>(kOutGain * gain_ * kf_ * y);
}

}  // namespace monza
