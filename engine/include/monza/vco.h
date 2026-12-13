#pragma once
// Voltage-controlled oscillators 1, 2 and 3 (board C, 13c5a8.pdf PDF p.23, 25, 27).
//
// Original: exponential converter (matched pair 2C746 in Osc 1/2, plain 2N5172 in Osc 3) driving
// a ramp integrator (15 nF; 1 uF in Osc 3) with a hysteretic switch. Modelled here as a phase
// accumulator whose rate is  f = f_ref * 2^(dial law + CV / sensitivity)  (the integrator +
// Schmitt trigger is an ideal relaxation oscillator at these rates) with band-limited edges
// (PolyBLEP for steps, PolyBLAMP for slope corners). Waveform shapes follow the factory
// drawings (EMS SM.pdf p.22-26). Dial law, sensitivities and levels are the factory targets.
#include "monza/tolerance.h"
#include "monza/util.h"

namespace monza {

class Vco {
 public:
  enum class Kind { Osc1, Osc2, Osc3 };

  // Factory dial calibration (EMS SM.pdf): dial 6 = 261 Hz (Osc 1/2), dial 8 = 63 Hz (Osc 3);
  // 1.5 octave per dial division (service manual, user manual).
  static constexpr double kOctPerDivision = 1.5;
  static double refDial(Kind k) { return k == Kind::Osc3 ? 8.0 : 6.0; }
  static double refHz(Kind k) { return k == Kind::Osc3 ? 63.0 : 261.0; }
  static double sensitivity(Kind k) { return k == Kind::Osc3 ? 0.26 : 0.32; }  // V / octave
  static double dialToHz(Kind k, double dial);  // nominal

  struct Out { float a, b; };  // Osc1: a = sine, b = ramp. Osc2: a = pulse, b = triangle/ramp.
                               // Osc3: a = square (pulse), b = triangle/ramp.
  // Nominal peak-to-peak levels (EMS SM.pdf), volts.
  static void nominalVpp(Kind k, double& a, double& b);

  explicit Vco(Kind k = Kind::Osc1) : kind_(k) {}
  void setIndex(int i) { index_ = i; }
  void prepare(double fs);
  void reset() { phase_ = 0.0; }
  void setTolerance(const Tolerance& t);
  // Dial 0..10 and shape 0..10. The dial change is ramped over nCore samples.
  void setControls(float dial, float shape, int nCore);
  // Extra frequency modulation in octaves (e.g. Osc 3 leakage into Osc 2).
  void setExtraOctaves(float o) { extraOct_ = o; }
  // cvColumnVolts: voltage on the oscillator's CV column of the matrix.
  Out process(float cvColumnVolts);
  double phase() const { return phase_; }
  double lastFrequency() const { return lastHz_; }

 private:
  Kind kind_;
  int index_ = 0;
  double fs_ = 192000.0;
  double phase_ = 0.0;
  double octNow_ = 0.0, octInc_ = 0.0, octTarget_ = 0.0;  // dial-law octaves relative to the reference
  float shape_ = 5.0f;
  float extraOct_ = 0.0f;
  double lastHz_ = 0.0;
  // tolerance-derived
  double dialSlope_ = 1.0, trim_ = 0.0, sens_ = 1.0, ampA_ = 1.0, ampB_ = 1.0, dcA_ = 0.0, dcB_ = 0.0;
  double shaperDrive_ = 1.0;
  double vppA_ = 1.0, vppB_ = 1.0;
};

}  // namespace monza
