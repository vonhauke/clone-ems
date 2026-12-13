#include "monza/input_amp.h"

namespace monza {

void InputAmp::prepare(double fs) {
  micHp_.setCutoff(kMicCouplingHz, fs);
  reset();
}

void InputAmp::setTolerance(const Tolerance& t) {
  gainScale_ = t.scale(tolkey::kInGain + index_, 0.05);
}

float InputAmp::process(float vin) {
  float y;
  if (mic_) y = static_cast<float>(kMicGain * gainScale_) * micHp_.process(vin);
  else y = static_cast<float>(kLineGain * gainScale_) * vin;
  // Discrete amplifier on +12 / -9 V rails.
  return softClip(y, 10.5f, -7.5f);
}

}  // namespace monza
