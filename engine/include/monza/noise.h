#pragma once
// Noise generator (board C, 13c5a8.pdf PDF p.29): reverse-biased transistor junction (Q106,
// selected by ear at the factory), amplifier, level trimmer PR22 (3 Vpp at Colour 5),
// passive tilt network (Colour). Modelled as Gaussian white noise with the factory level,
// split into a low and a high branch (complementary, so the centre position is flat/white).
#include <cstdint>

#include "monza/util.h"

namespace monza {

class Noise {
 public:
  static constexpr double kVppAtCentre = 3.0;       // EMS SM.pdf p.28
  static constexpr double kBandwidthHz = 100000.0;  // ASSUMPTION: bandwidth over which 3 Vpp is read
  static constexpr double kToneCornerHz = 1254.0;   // 1 / (2 pi 2k7 47 nF), as the output tone control

  void prepare(double fs, uint64_t seed);
  void reset();
  void setColour(float knob);  // 0..10: 0 = low (red), 5 = white, 10 = high (blue)
  float process();

 private:
  float white();
  uint64_t s_ = 0x9E3779B97F4A7C15ull;
  float sigma_ = 0.5f;
  float wLow_ = 1.0f, wHigh_ = 1.0f;
  OnePoleLP lp_;
};

}  // namespace monza
