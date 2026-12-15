#pragma once
// Spring reverberation unit (board A, 13c5a8.pdf PDF p.13): drive amplifier, two springs
// in the tank (delays of 25 and 30 ms, EMS Handbook), pick-up amplifier and a voltage
// controlled mixer built around the JFET Q10 (Mix = VR5 plus the CV column).
//
// Model (Parker's structure, as used in iVCS3): each spring is a feedback loop around a delay
// of the transit time, a chain of first-order allpass sections (dispersion: low frequencies
// arrive later, the "chirp") and a loss lowpass; the two loops are summed. The tank runs at
// ~24 kHz (the springs do not carry more than ~5 kHz): the core-rate signal is lowpassed and
// decimated in, and the tank output is interpolated and lowpassed out.
//  - drive amplifier: symmetric soft clipping ("the reverb amplifier should clip
//    symmetrically", EMS SM.pdf p.13);
//  - Mix: dry at 0, reverberation starts to rise at 2 on the knob (PR3), the CV column adds
//    -2 V (0 % mix) .. +2 V (100 % mix) (Handbook); the JFET curve is taken as a linear
//    crossfade (ASSUMPTION);
//  - there is no measurement of the original tank: decay, density and brightness are tuned by
//    ear (docs/pendencias.md, "Etapa 5").
#include <cstdint>
#include <vector>

#include "monza/tolerance.h"
#include "monza/util.h"

namespace monza {

class SpringReverb {
 public:
  static constexpr double kTankHz = 24000.0;        // working rate of the tank (approx.)
  static constexpr double kSpringSec[2] = {0.025, 0.030};
  static constexpr int kAllpassStages = 24;
  static constexpr double kAllpassCoef = -0.55;     // negative: low frequencies delayed more
  static constexpr double kFeedback = 0.90;         // per pass: ~2 s of decay at low frequencies (SOS)
  static constexpr double kLossHz = 3500.0;         // springs lose the high frequencies
  static constexpr double kWetGain = 0.8;           // per spring
  static constexpr double kDriveLimit = 3.0;        // V: drive amplifier clips (5 Vpp max)
  static constexpr double kOutLimit = 3.0;          // V
  static constexpr double kMixKnobStart = 2.0;      // the reverb starts at 2 (PR3)

  void prepare(double coreFs);
  void reset();
  void setTolerance(const Tolerance& t);
  void setMix(float knob) { mixKnob_ = knob; }      // 0..10
  // inColumnVolts: reverb input column (G); mixCvColumnVolts: Mix CV column (M).
  // Returns the mixed signal in volts (before the level pot).
  float process(float inColumnVolts, float mixCvColumnVolts);

  // Mix fraction 0..1 for a knob and a CV (volts at the column), for tests.
  static double mixFraction(double knob, double cvColumnVolts);

 private:
  struct Allpass { float a = 0.0f, z = 0.0f; float process(float x) { const float y = a * x + z; z = x - a * y; return y; } };
  struct Spring {
    std::vector<float> line;
    int pos = 0;
    Allpass ap[kAllpassStages];
    OnePoleLP loss;
    OnePoleHP dc;
    float fb = 0.0f;
    float step(float x);
  };

  double fs_ = 192000.0, tankFs_ = 24000.0;
  int decim_ = 8, phase_ = 0;
  float mixKnob_ = 0.0f;
  OnePoleLP aa_[4], out_[2];
  Spring spring_[2];
  float wetPrev_ = 0.0f, wetCur_ = 0.0f;
  double lenScale_[2] = {1.0, 1.0}, fbScale_ = 1.0;
};

}  // namespace monza
