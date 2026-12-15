#include "monza/envelope.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "monza/matrix.h"

namespace monza {

namespace {
// Decay knob (0..10) -> full-scale decay time in seconds. The middle points are the 11 measured
// on a 1969 VCS3 for iVCS3 (Giordani & Petrolati, ICSC 2015); the ends follow the factory text:
// the first sets the free-running trapezoid to ~65 Hz (PR12) and the last "exceeds 15 s".
constexpr double kDecayTable[11] = {0.0034, 0.010, 0.028, 0.116, 0.425, 1.6, 4.4, 7.5, 9.5, 11.0, 20.0};
}  // namespace

void Envelope::prepare(double fs) {
  fs_ = fs;
  dt_ = 1.0 / fs;
  reset();
}

void Envelope::reset() {
  phase_ = Phase::Off;
  p_ = 0.0;
  timer_ = 0.0;
  recycled_ = false;
  decOct_ = 0.0;
}

void Envelope::setTolerance(const Tolerance& t) {
  const uint64_t b = tolkey::kEnvelope;
  attScale_ = t.scale(b + 0, 0.20);     // attack pot / C46
  decScale_ = t.scale(b + 1, 0.20);     // decay summer
  onScale_ = t.scale(b + 2, 0.15);      // C48 and R143
  vth_ = kOffThreshold + t.offset(b + 3, 0.25);  // Vp of Q45 (critical)
  capScale_ = t.scale(b + 4, 0.10);     // C48 on the Off time
  leak_ = kVcaLeak * t.scale(b + 5, 0.5);
  vcaGain_ = kVcaGain * t.scale(b + 6, 0.05);
  recompute();
}

void Envelope::recompute() {
  attSec_ = attackSeconds(attack_) * attScale_;
  onSec_ = onSeconds(on_);
  offSec_ = offSeconds(off_);
  decBaseSec_ = decaySeconds(decay_) * decScale_;
}

void Envelope::setControls(float attack, float on, float decay, float off) {
  attack_ = std::clamp(attack, 0.0f, 10.0f);
  on_ = std::clamp(on, 0.0f, 10.0f);
  decay_ = std::clamp(decay, 0.0f, 10.0f);
  off_ = std::clamp(off, 0.0f, 10.0f);
  if (attack_ != lastKnobs_[0] || on_ != lastKnobs_[1] || decay_ != lastKnobs_[2] || off_ != lastKnobs_[3]) {
    lastKnobs_[0] = attack_; lastKnobs_[1] = on_; lastKnobs_[2] = decay_; lastKnobs_[3] = off_;
    recompute();
  }
}

double Envelope::attackSeconds(double knob) {
  return kAttackMinSec * std::pow(kAttackMaxSec / kAttackMinSec, std::clamp(knob, 0.0, 10.0) / 10.0);
}

double Envelope::decaySeconds(double knob) {
  const double k = std::clamp(knob, 0.0, 10.0);
  const int i = std::min(static_cast<int>(k), 9);
  const double f = k - i;
  return kDecayTable[i] + (kDecayTable[i + 1] - kDecayTable[i]) * f;
}

double Envelope::onSeconds(double knob) const {
  return kOnMaxSec * onScale_ * logTaper(std::clamp(knob, 0.0, 10.0) / 10.0);
}

double Envelope::offSeconds(double knob) const {
  const double w = logTaper(std::clamp(knob, 0.0, 10.0) / 10.0);
  const double r = kOffR0 + kOffPotOhms * w;
  const double vinf = kOffSupply * kOffRb / (r + kOffRb);
  if (vinf <= vth_ * 1.0001) return std::numeric_limits<double>::infinity();
  const double tau = kOffCap * capScale_ * (r * kOffRb / (r + kOffRb));
  return tau * std::log(vinf / (vinf - vth_));
}

float Envelope::process(float cvVolts) {
  decOct_ = cvVolts / (kDecayVoltsPerOct * kPinReference);
  // A press always (re)starts from the current voltage.
  if (gate_ && (phase_ == Phase::Off || phase_ == Phase::Decay)) {
    phase_ = Phase::Attack;
    recycled_ = false;
    timer_ = 0.0;
  }
  switch (phase_) {
    case Phase::Off: {
      const double t = offSec_;
      if (std::isfinite(t)) {
        timer_ += dt_ / std::max(t, 1e-6);
        if (timer_ >= 1.0) { phase_ = Phase::Attack; recycled_ = true; timer_ = 0.0; }
      }
      break;
    }
    case Phase::Attack: {
      p_ += dt_ / attSec_;
      if (p_ >= 1.0) { p_ = 1.0; phase_ = Phase::On; timer_ = 0.0; }
      break;
    }
    case Phase::On: {
      if (gate_) { timer_ = 0.0; break; }  // held at full while the button is down
      double t = onSec_;
      if (recycled_) t *= kOnRecycleFactor;
      if (t <= 1e-6) { phase_ = Phase::Decay; break; }
      timer_ += dt_ / t;
      if (timer_ >= 1.0) { phase_ = Phase::Decay; timer_ = 0.0; }
      break;
    }
    case Phase::Decay: {
      const double t = std::clamp(decBaseSec_ * std::exp2(decOct_), 1e-3, 600.0);
      p_ -= dt_ / t;
      if (p_ <= 0.0) { p_ = 0.0; phase_ = Phase::Off; timer_ = 0.0; }
      break;
    }
  }
  return trapezoid();
}

float Envelope::modulate(float in) const {
  const double g = vcaGain_ * (p_ + (1.0 - p_) * leak_);
  const double bend = kVcaCurve * 4.0 * p_ * (1.0 - p_);  // JFET triode curvature, mid-gain only
  const double out = g * (in + bend * in * in);
  return softClip(static_cast<float>(out), static_cast<float>(kOutLimit), static_cast<float>(-kOutLimit), 0.85f);
}

}  // namespace monza
