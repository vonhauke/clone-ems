#pragma once
// Input amplifiers 1 and 2 (board B, 13c5a8.pdf PDF p.21): discrete inverting op-amp,
// Rf = 100 kohm. Line input through 47 kohm (gain -2.13), microphone through 470 ohm
// (gain -213, AC coupled by 2.5 uF). Output -> 5 kohm log level pot -> rows 8 / 9.
#include "monza/tolerance.h"
#include "monza/util.h"

namespace monza {

class InputAmp {
 public:
  static constexpr double kLineGain = -100.0 / 47.0;    // R159 / R307
  static constexpr double kMicGain = -100000.0 / 470.0; // R159 / R158
  static constexpr double kMicCouplingHz = 60.0;        // C105 2.5 uF with ~1 kohm (ASSUMPTION)

  void prepare(double fs);
  void reset() { micHp_.reset(); }
  void setIndex(int i) { index_ = i; }
  void setTolerance(const Tolerance& t);
  void setMic(bool mic) { mic_ = mic; }
  // Amplifier output (before the level pot), volts.
  float process(float vin);

 private:
  int index_ = 0;
  bool mic_ = false;
  double gainScale_ = 1.0;
  OnePoleHP micHp_;
};

}  // namespace monza
