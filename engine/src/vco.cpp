#include "monza/vco.h"

#include <algorithm>
#include <cmath>

#include "monza/matrix.h"

namespace monza {

namespace {
inline double polyBlep(double t, double dt) {
  if (t < dt) { t /= dt; return t + t - t * t - 1.0; }
  if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
  return 0.0;
}
// Integral of polyBlep (slope-corner correction), scaled by dt.
inline double polyBlamp(double t, double dt) {
  if (t < dt) { t = t / dt - 1.0; return -1.0 / 3.0 * t * t * t * dt; }
  if (t > 1.0 - dt) { t = (t - 1.0) / dt + 1.0; return 1.0 / 3.0 * t * t * t * dt; }
  return 0.0;
}
// distance (in phase) after a given event position, wrapped to [0,1)
inline double after(double phase, double event) {
  double d = phase - event;
  return d - std::floor(d);
}
}  // namespace

double Vco::dialToHz(Kind k, double dial) {
  return refHz(k) * std::exp2(kOctPerDivision * (dial - refDial(k)));
}

void Vco::nominalVpp(Kind k, double& a, double& b) {
  switch (k) {
    case Kind::Osc1: a = 1.5; b = 1.5; break;   // sine, ramp   (EMS SM.pdf p.22)
    case Kind::Osc2: a = 2.0; b = 3.5; break;   // pulse, ramp  (EMS SM.pdf p.24)
    default: a = 5.0; b = 6.0; break;           // square, triangle (EMS SM.pdf p.26)
  }
}

void Vco::prepare(double fs) {
  fs_ = fs;
  nominalVpp(kind_, vppA_, vppB_);
  reset();
}

void Vco::setTolerance(const Tolerance& t) {
  const uint64_t base = tolkey::kOsc + static_cast<uint64_t>(index_) * 16;
  const bool lfo = kind_ == Kind::Osc3;
  dialSlope_ = t.scale(base + 0, 0.01);               // pot law within +-2 % of 1.5 oct/div
  trim_ = t.offset(base + 1, 0.01);                   // trimmer residual, octaves
  sens_ = t.scale(base + 2, lfo ? 0.03 : 0.0003);     // tracking: Osc 1/2 beat <= 3 Hz from 261 Hz to ~2 kHz
  ampA_ = t.scale(base + 3, 0.05);
  ampB_ = t.scale(base + 4, 0.05);
  const double dcMax = kind_ == Kind::Osc1 ? 0.02 : 0.15;  // Osc 2/3 are not symmetric about 0 V
  dcA_ = t.offset(base + 5, dcMax);
  dcB_ = t.offset(base + 6, dcMax);
  shaperDrive_ = 1.0 + t.offset(base + 7, 0.04);      // sine shaper imperfection (Osc 1)
}

void Vco::setControls(float dial, float shape, int nCore) {
  shape_ = shape;
  const double d = std::clamp<double>(dial, 0.0, 10.0);
  octTarget_ = kOctPerDivision * dialSlope_ * (d - refDial(kind_)) + trim_;
  if (nCore <= 0) { octNow_ = octTarget_; octInc_ = 0.0; }
  else octInc_ = (octTarget_ - octNow_) / nCore;
}

Vco::Out Vco::process(float cvColumnVolts) {
  // Frequency
  octNow_ += octInc_;
  const double cvOct = cvColumnVolts / (kPinReference * sensitivity(kind_)) * sens_;
  const double hz = refHz(kind_) * std::exp2(octNow_ + cvOct + extraOct_);
  lastHz_ = hz;
  const double dt = std::min(hz / fs_, 0.49);

  // Shape -> fraction of the cycle spent falling (d); rising fraction r = 1 - d.
  double d;
  if (kind_ == Kind::Osc1) d = std::clamp(0.5 + (shape_ - 5.0) * 0.08, 0.1, 0.9);  // ASSUMPTION: range
  else d = std::clamp(shape_ / 10.0, 0.01, 0.99);
  const double r = 1.0 - d;

  const double ph = phase_;
  // Skewed triangle in [-1, 1]
  double tri = ph < r ? -1.0 + 2.0 * ph / r : 1.0 - 2.0 * (ph - r) / d;
  // slope corners: at phase 0 (min) and at r (max)
  const double slopeUp = 2.0 / r, slopeDn = -2.0 / d;
  tri += (slopeUp - slopeDn) * polyBlamp(after(ph, 0.0), dt);      // slope goes dn -> up
  tri += (slopeDn - slopeUp) * polyBlamp(after(ph, r), dt);        // slope goes up -> dn

  Out o{};
  if (kind_ == Kind::Osc1) {
    // Triangle -> sine shaper (diode network); drive 1 = ideal sine.
    const double a = 1.5707963267948966 * shaperDrive_;
    const double sine = std::sin(a * tri) / std::sin(a);
    // Ramp (integrator output, rising sawtooth), not affected by the shape control.
    double saw = 2.0 * ph - 1.0;
    saw -= polyBlep(ph, dt) * 1.0;  // step of -2 at wrap, amplitude 1 => correction of 1 * blep
    o.a = static_cast<float>(0.5 * vppA_ * ampA_ * sine + dcA_);
    o.b = static_cast<float>(0.5 * vppB_ * ampB_ * saw + dcB_);
  } else {
    // Pulse: high while falling (width = shape/10: 0 at shape 0, 100 % at 10).
    double p = ph < r ? -1.0 : 1.0;
    p += polyBlep(after(ph, 0.0), dt) * -1.0;  // falling edge at wrap (+1 -> -1): correction -blep... see below
    p += polyBlep(after(ph, r), dt) * 1.0;     // rising edge at r (-1 -> +1)
    o.a = static_cast<float>(0.5 * vppA_ * ampA_ * p + dcA_);
    o.b = static_cast<float>(0.5 * vppB_ * ampB_ * tri + dcB_);
  }
  phase_ += dt;
  if (phase_ >= 1.0) phase_ -= std::floor(phase_);
  return o;
}

}  // namespace monza
