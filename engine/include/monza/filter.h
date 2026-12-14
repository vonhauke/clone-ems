#pragma once
// Filter/Oscillator (board B, 13c5a8.pdf PDF p.17, drawing "VCS 3/1553/CCT 5").
//
// Diode ladder: two strings of 1N4148 (D10-D23) with four 0.1 uF capacitors across them
// (C33-C36), fed by a long-tailed pair whose tail current I0 comes from an exponential
// converter (Q20/Q21). Response = feedback around the ladder through the JFET Q26.
//
// Large-signal model of Civolani & Fontana (DAFx-08, eq. 30; the form used by Zambon &
// Fontana, DAFx-11), with v1..v4 the differential voltages on the four capacitors:
//   dv1/dt = I0/2C [ tanh((u - kf*y)/2VT) + tanh((v2-v1)/2g) ]
//   dv2/dt = I0/2C [ tanh((v3-v2)/2g)    - tanh((v2-v1)/2g) ]
//   dv3/dt = I0/2C [ tanh((v4-v3)/2g)    - tanh((v3-v2)/2g) ]
//   dv4/dt = I0/2C [ -tanh(v4/6g)        - tanh((v4-v3)/2g) ]
// g = eta*VT (1N4148: eta = 1.836), u = signal at the pair, y = v4 after the coupling
// capacitor of the feedback path, kf = feedback gain. Integrated with the trapezoidal rule
// and Newton-Raphson on the four states. The module output is kf*y (the paper's op-amp
// output), scaled so that the factory set-up gives the factory level.
//
// Calibration (worked out with a reference simulation of these equations, see
// docs/pendencias.md, "Etapa 4"):
//  - loop gain 1 (onset of oscillation) at kf = 0.5 + 4.85: Response 5 -> "oscillates only
//    above 5 for all frequency settings" (EMS SM.pdf p.16);
//  - Response 10, F 5: oscillation at 261 Hz (PR6) with 1.5 Vpp (EMS SM.pdf p.16);
//  - input divider R84 8K2 / R85 2K2: with that output scaling the passband gain at
//    Response 0 comes out close to 1 (a consistency check, not a fit).
#include <cstdint>

#include "monza/tolerance.h"
#include "monza/util.h"

namespace monza {

class Filter {
 public:
  static constexpr double kRefHz = 261.0;            // F 5, Response 10 (PR6)
  static constexpr double kOctPerDivision = 1.1;     // F 0..10 ~ 6 Hz .. 12 kHz (ASSUMPTION, see pendencias)
  static constexpr double kSensitivity = 0.2;        // V/octave including the 2k7 pin (SOS, Handbook)
  static constexpr double kInputDivider = 2200.0 / (8200.0 + 2200.0);  // R85 / (R84 + R85)
  static constexpr double kThresholdK = 4.8496;      // linearised ladder: loop gain 1 at kf = 0.5 + this
  static constexpr double kI0Ref = 33.153e-6;        // tail current giving 261 Hz at Response 10
  static constexpr double kOutGain = 6.446;          // 1.5 Vpp of oscillation at Response 10, F 5
  static constexpr double kCapF = 0.1e-6;            // C33-C36
  static constexpr double kVt = 0.026;
  static constexpr double kEta = 1.836;              // 1N4148 emission coefficient (Civolani & Fontana)
  static constexpr double kCouplingHz = 2.0;         // feedback coupling (paper: C7/R7 220 nF, 390 k) (ASSUMPTION)
  static constexpr double kSlewSec = 0.0089;         // C31 10 uF on the expo base node, ~0.9 kohm (ASSUMPTION)
  static constexpr double kNoiseVolts = 1e-6;        // input-referred noise: lets oscillation start

  // Oscillation frequency for a tail current, nominal (Response 10).
  static double dialToHz(double dial) { return kRefHz * std::exp2(kOctPerDivision * (dial - 5.0)); }

  void prepare(double fs);
  void reset();
  void setTolerance(const Tolerance& t);
  // Frequency and Response knobs 0..10; the frequency change is ramped over nCore samples.
  void setControls(float frequency, float response, bool slew, int nCore);
  // inColumnVolts: signal input column (H). cvColumnVolts: frequency CV column (N).
  float process(float inColumnVolts, float cvColumnVolts);

  // Nominal oscillation frequency (Response 10) for the present tail current.
  double lastFrequency() const { return lastHz_; }
  int lastIterations() const { return iters_; }
  double feedbackGain() const { return kf_; }

 private:
  void deriv(const double v[4], double u, double y, double out[4]) const;

  double fs_ = 192000.0, T_ = 1.0 / 192000.0;
  double v_[4] = {0.0, 0.0, 0.0, 0.0};
  double fPrev_[4] = {0.0, 0.0, 0.0, 0.0};
  bool havePrev_ = false;
  double z_ = 0.0, zA_ = 0.0;           // feedback coupling capacitor (lowpass state of v4)
  double i0_ = kI0Ref, kf_ = 0.5;
  double octNow_ = 0.0, octInc_ = 0.0, octSlewed_ = 0.0, slewA_ = 1.0;
  bool slew_ = true, slewPrimed_ = false;
  double lastHz_ = kRefHz;
  int iters_ = 0;
  uint32_t rng_ = 0x2545F491u;
  // tolerance-derived
  double dialSlope_ = 1.0, trim_ = 0.0, sens_ = 1.0, kScale_ = 1.0, gain_ = 1.0, offset_ = 0.0;
};

}  // namespace monza
