#pragma once
// Ring modulator (board B, 13c5a8.pdf PDF p.19, drawing "VCS 3/1553/CCT 6").
//
// "Double balanced modulator": transistor quad IC4 (TAB101) over a matched pair Q34/Q35
// (2C746 on later models) with 1K emitter resistors (R117/R118) - a Gilbert cell, not a diode
// ring. Input A (PB21 -> Q32 follower -> C42 2.5 uF / R108 6K8) drives the quad; input B
// (PB22 -> Q33 -> C44 2.5 uF / R112 6K8) drives the degenerated lower pair. Output through
// Q37 and the level pot VR6 (5K log) to row 13.
//
// Model (after Hoffmann-Burchardi, DAFx-09, as used by iVCS3):
//   out = G * tanh(sA a)/sA * tanh(sB b)/sB + leakage(a) + leakage(b)
// The quad switches (stronger tanh), the degenerated pair is nearly linear. Leakage
// ("breakthrough") after factory trimming: typically 5 mVpp, at most 10 mVpp, with 1.5 Vpp on
// one input (EMS SM.pdf p.18; project decision: modelled in volts), as fundamental plus second
// harmonic (PR10/PR11 and PR8/PR9 trim them).
#include <cstdint>

#include "monza/tolerance.h"
#include "monza/util.h"

namespace monza {

class RingMod {
 public:
  static constexpr double kInputHz = 9.4;      // C42/C44 2.5 uF into ~6k8 (ASSUMPTION: load)
  static constexpr double kGain = 4.0;         // 1/V: 1.5 Vpp on both inputs -> ~1.8 Vpp at 2f (ASSUMPTION)
  static constexpr double kSatA = 0.73;        // 1/V: quad, ~10 % compression at 0.75 V peak (ASSUMPTION)
  static constexpr double kSatB = 0.35;        // 1/V: degenerated pair, ~4 % (ASSUMPTION)
  static constexpr double kOutLimit = 3.0;     // V peak: output level 6 Vpp (13c5a8.pdf p.7)
  static constexpr double kLeak1 = 0.002333;   // fundamental: 3.5 mVpp with 1.5 Vpp in
  static constexpr double kLeak2 = 0.002667;   // second harmonic: 1.5 mVpp with 1.5 Vpp in
  static constexpr double kOutputHz = 2.0;     // DC block at the output (ASSUMPTION)

  void prepare(double fs);
  void reset();
  void setTolerance(const Tolerance& t);
  // Column voltages of inputs A (column E) and B (column F).
  float process(float aColumnVolts, float bColumnVolts);

 private:
  OnePoleHP hpA_, hpB_, hpOut_;
  double leakA1_ = kLeak1, leakA2_ = kLeak2, leakB1_ = kLeak1, leakB2_ = kLeak2;
  double asym_ = 0.0;
};

}  // namespace monza
