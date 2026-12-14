#include "monza/ring_mod.h"

#include <cmath>

namespace monza {

void RingMod::prepare(double fs) {
  hpA_.setCutoff(kInputHz, fs);
  hpB_.setCutoff(kInputHz, fs);
  hpOut_.setCutoff(kOutputHz, fs);
  reset();
}

void RingMod::reset() {
  hpA_.reset();
  hpB_.reset();
  hpOut_.reset();
}

void RingMod::setTolerance(const Tolerance& t) {
  const uint64_t b = tolkey::kRing;
  // Trimmed breakthrough: nominal is the typical 5 mVpp; a unit can be up to 1.9 x worse (< 10 mVpp).
  auto worse = [&](uint64_t k) { return 1.0 + 0.45 * t.amount() * (1.0 + t.unit(k)); };
  leakA1_ = kLeak1 * worse(b + 0) * (t.unit(b + 4) < 0.0 && t.amount() > 0.0f ? -1.0 : 1.0);
  leakA2_ = kLeak2 * worse(b + 1);
  leakB1_ = kLeak1 * worse(b + 2) * (t.unit(b + 5) < 0.0 && t.amount() > 0.0f ? -1.0 : 1.0);
  leakB2_ = kLeak2 * worse(b + 3);
  asym_ = t.offset(b + 6, 0.03);  // mismatch of the quad: uneven halves of the product
}

float RingMod::process(float aColumnVolts, float bColumnVolts) {
  const double a = hpA_.process(aColumnVolts);
  const double b = hpB_.process(bColumnVolts);
  const double ta = std::tanh(kSatA * a) / kSatA;
  const double tb = std::tanh(kSatB * b) / kSatB;
  double y = kGain * ta * tb * (1.0 + asym_ * (ta > 0.0 ? 1.0 : -1.0));
  y += leakA1_ * a + leakA2_ * a * a + leakB1_ * b + leakB2_ * b * b;
  y = kOutLimit * std::tanh(y / kOutLimit);
  return hpOut_.process(static_cast<float>(y));
}

}  // namespace monza
