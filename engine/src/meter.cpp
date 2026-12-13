#include "monza/meter.h"

#include <algorithm>
#include <cmath>

#include "monza/util.h"

namespace monza {

namespace {
constexpr double kPinRef = 10000.0 / 12700.0;
constexpr double kControlFullScale = 1.0;                // volts
constexpr double kSignalFullScaleAvg = 2.0 * 2.0 / kPi;  // mean |x| of a 4 Vpp sine
constexpr double kNeedleHz = 1.5;                        // moving-coil ballistics (ASSUMPTION)
}  // namespace

void Meter::prepare(double fs) {
  fs_ = fs;
  w_ = 2.0 * kPi * kNeedleHz;
  rectA_ = 1.0 - std::exp(-1.0 / (0.02 * fs));  // rectifier smoothing ~20 ms
  reset();
}

void Meter::reset() { rect_ = pos_ = vel_ = 0.0; }

void Meter::process(float vcol) {
  const double v = vcol / kPinRef;
  double target;
  if (control_) {
    target = v / kControlFullScale;
  } else {
    rect_ += rectA_ * (std::abs(v) - rect_);
    target = rect_ / kSignalFullScaleAvg;
  }
  // Second-order needle (semi-implicit Euler at the core rate).
  const double dt = 1.0 / fs_;
  vel_ += dt * (w_ * w_ * (target - pos_) - 2.0 * zeta_ * w_ * vel_);
  pos_ += dt * vel_;
  const double lo = control_ ? -1.05 : -0.02, hi = 1.05;
  if (pos_ < lo) { pos_ = lo; vel_ = 0.0; }
  if (pos_ > hi) { pos_ = hi; vel_ = 0.0; }
}

}  // namespace monza
