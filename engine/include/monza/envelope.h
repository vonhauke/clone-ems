#pragma once
// Envelope shaper: trapezoid generator and linear modulator ("VCA")
// (board B, 13c5a8.pdf PDF p.15, drawing "VCS 3/1552/CCT 4").
//
// Blocks of the circuit: anti-log decay control summer, clamped integrator for the attack and
// decay slopes (C46 1 uF), RC integrator for the On and Off times (C48 2.5 uF, Q45 as a
// selected FET), hysteretic switch, linear modulator with the JFET Q48.
//
// The model keeps the behaviour, not the transistors:
//  - phases Off -> Attack -> On -> Decay -> Off; with a pressed Attack button (or the keyboard
//    trigger) the envelope always goes to the attack phase starting from the CURRENT voltage,
//    holds at full while the button is held, and only then runs On and Decay (Giordani &
//    Petrolati, iVCS3, figs. 10-12);
//  - it recycles by itself after the Off time, unless the Off time is infinite (the position
//    that "inhibits recycling"): the Off timer is an RC charge towards a supply through the
//    pot, which never reaches the threshold Vp of Q45 above ~6.6 on the knob (EMS SM.pdf p.16:
//    "must not recycle with Off at 10, so check it doesn't on 7");
//  - the Decay slope is divided/multiplied by 2^(CV / 0.4 V) (anti-log summer, 0.4 V/octave).
// All the times are calibrated to the factory alignment text (EMS SM.pdf p.16, "Envelope
// Shaper") and to the measurements of iVCS3 (Decay knob). See docs/pendencias.md, "Etapa 5".
#include <cmath>
#include <cstdint>

#include "monza/tolerance.h"
#include "monza/util.h"

namespace monza {

class Envelope {
 public:
  enum class Phase { Off, Attack, On, Decay };

  // Trapezoid output: +3 V when off, -3 V when on (VCS3 specification; the "inverted polarity"
  // is a trait of the original, see docs/pendencias.md).
  static constexpr double kTrapOffVolts = 3.0;
  static constexpr double kTrapOnVolts = -3.0;
  static constexpr double kAttackMinSec = 0.002;   // spec: 2 ms ... ~1 s
  static constexpr double kAttackMaxSec = 1.0;
  static constexpr double kOnMaxSec = 5.0;         // pressed once: ~5 s (min 4 s)
  static constexpr double kOnRecycleFactor = 0.5;  // when it recycles by itself: 2.5 s
  static constexpr double kDecayVoltsPerOct = 0.4;
  // Off timer: RC charge of C48 (effective) through the 1M log pot towards the supply, loaded by Rb.
  static constexpr double kOffSupply = 12.0;
  static constexpr double kOffThreshold = 3.75;    // Vp of Q45, 3.5 .. 4.0 nominal
  static constexpr double kOffR0 = 2700.0;
  static constexpr double kOffPotOhms = 1.0e6;
  static constexpr double kOffRb = 100.0e3;
  static constexpr double kOffCap = 9.8e-6;        // effective: gives 10 ms at Off 0
  // Linear modulator (Q48): maximum gain from column volts to the row, leak and curvature.
  static constexpr double kVcaGain = 1.6;          // with the pin (x0.79): output >= input at full
  static constexpr double kVcaLeak = 3e-4;         // zero-signal rejection after PR7
  static constexpr double kVcaCurve = 0.04;        // 1/V second-order term, largest at mid gain
  static constexpr double kOutLimit = 3.0;         // V: 5 Vpp maximum

  void prepare(double fs);
  void reset();
  void setTolerance(const Tolerance& t);
  // Knobs 0..10: Attack, On, Decay, Off.
  void setControls(float attack, float on, float decay, float off);
  void setGate(bool pressed) { gate_ = pressed; }
  // Advance one sample; decayCvColumnVolts is the voltage of the Decay column (L).
  // Returns the trapezoid output in volts.
  float process(float decayCvColumnVolts);
  float trapezoid() const { return static_cast<float>(kTrapOffVolts + (kTrapOnVolts - kTrapOffVolts) * p_); }
  // Linear modulator: input column volts (D) -> signal (before the level pot).
  float modulate(float inColumnVolts) const;
  float position() const { return static_cast<float>(p_); }
  Phase phase() const { return phase_; }

  // Times for a knob position (seconds). Off may be infinite.
  static double attackSeconds(double knob);
  static double decaySeconds(double knob);
  double onSeconds(double knob) const;
  double offSeconds(double knob) const;

 private:
  void recompute();

  double fs_ = 192000.0, dt_ = 1.0 / 192000.0;
  float attack_ = 0.0f, on_ = 0.0f, decay_ = 0.0f, off_ = 0.0f;
  float lastKnobs_[4] = {-1.0f, -1.0f, -1.0f, -1.0f};
  double attSec_ = 0.002, onSec_ = 0.0, offSec_ = 0.01, decBaseSec_ = 0.0034;
  bool gate_ = false, recycled_ = false;
  Phase phase_ = Phase::Off;
  double p_ = 0.0;      // 0 = off (resting), 1 = fully on
  double timer_ = 0.0;  // fraction elapsed of the On or Off time
  double decOct_ = 0.0;
  // Tolerance.
  double attScale_ = 1.0, decScale_ = 1.0, onScale_ = 1.0, vth_ = kOffThreshold, capScale_ = 1.0;
  double leak_ = kVcaLeak, vcaGain_ = kVcaGain;
};

}  // namespace monza
