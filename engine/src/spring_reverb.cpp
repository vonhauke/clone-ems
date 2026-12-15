#include "monza/spring_reverb.h"

#include <algorithm>
#include <cmath>

#include "monza/matrix.h"

namespace monza {

float SpringReverb::Spring::step(float x) {
  const float y = line[static_cast<size_t>(pos)];          // what left the spring this pass
  float z = y;
  for (auto& a : ap) z = a.process(z);                       // dispersion
  const float zl = dc.process(loss.process(z));
  line[static_cast<size_t>(pos)] = x + fb * zl;
  if (++pos >= static_cast<int>(line.size())) pos = 0;
  return z;
}

void SpringReverb::prepare(double coreFs) {
  fs_ = coreFs;
  decim_ = std::max(1, static_cast<int>(std::lround(coreFs / kTankHz)));
  tankFs_ = coreFs / decim_;
  for (auto& f : aa_) f.setCutoff(7000.0, coreFs);
  for (auto& f : out_) f.setCutoff(7000.0, coreFs);
  for (int s = 0; s < 2; ++s) {
    Spring& sp = spring_[s];
    const int n = std::max(8, static_cast<int>(std::lround(kSpringSec[s] * lenScale_[s] * tankFs_)));
    sp.line.assign(static_cast<size_t>(n), 0.0f);
    for (auto& a : sp.ap) a.a = static_cast<float>(kAllpassCoef);
    sp.loss.setCutoff(kLossHz, tankFs_);
    sp.dc.setCutoff(60.0, tankFs_);
    sp.fb = static_cast<float>(kFeedback * fbScale_);
  }
  reset();
}

void SpringReverb::reset() {
  for (auto& f : aa_) f.reset();
  for (auto& f : out_) f.reset();
  for (auto& sp : spring_) {
    std::fill(sp.line.begin(), sp.line.end(), 0.0f);
    sp.pos = 0;
    for (auto& a : sp.ap) a.z = 0.0f;
    sp.loss.reset();
    sp.dc.reset();
  }
  phase_ = 0;
  wetPrev_ = wetCur_ = 0.0f;
}

void SpringReverb::setTolerance(const Tolerance& t) {
  const uint64_t b = tolkey::kReverb;
  const double l0 = t.scale(b + 0, 0.03), l1 = t.scale(b + 1, 0.03), fb = t.scale(b + 2, 0.02);
  if (l0 == lenScale_[0] && l1 == lenScale_[1] && fb == fbScale_) return;   // called every block
  lenScale_[0] = l0;
  lenScale_[1] = l1;
  fbScale_ = fb;
  if (!spring_[0].line.empty()) prepare(fs_);   // re-tune the loops once, when already prepared
}

double SpringReverb::mixFraction(double knob, double cvColumnVolts) {
  // Knob 2 is -2 V (0 %), knob 10 is +2 V (100 %); the CV column adds volts (0.787 pin factor).
  const double volts = -2.0 + 0.5 * (std::clamp(knob, 0.0, 10.0) - kMixKnobStart) + cvColumnVolts / kPinReference;
  return std::clamp((volts + 2.0) / 4.0, 0.0, 1.0);
}

float SpringReverb::process(float in, float mixCv) {
  // Into the tank: anti-alias, decimate, drive amplifier, two springs.
  float x = in;
  for (auto& f : aa_) x = f.process(x);
  if (++phase_ >= decim_) {
    phase_ = 0;
    const float drive = static_cast<float>(kDriveLimit) * std::tanh(x / static_cast<float>(kDriveLimit));
    wetPrev_ = wetCur_;
    wetCur_ = static_cast<float>(kWetGain) * (spring_[0].step(drive) + spring_[1].step(drive));
  }
  // Out of the tank: interpolate and lowpass.
  const float frac = static_cast<float>(phase_) / static_cast<float>(decim_);
  float wet = wetPrev_ + (wetCur_ - wetPrev_) * frac;
  for (auto& f : out_) wet = f.process(wet);

  const float m = static_cast<float>(mixFraction(mixKnob_, mixCv));
  const float y = (1.0f - m) * in + m * wet;
  return softClip(y, static_cast<float>(kOutLimit), static_cast<float>(-kOutLimit), 0.85f);
}

}  // namespace monza
