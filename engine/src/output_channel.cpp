#include "monza/output_channel.h"

#include <algorithm>
#include <cmath>

namespace monza {

namespace {
// Knob position -> dB before the top limit. Steep around 4-6 like the JFET stage
// (the factory checks clipping "with level controls at about 6").
constexpr double kLevelTable[11] = {-80.0, -50.0, -39.0, -29.0, -19.0, -9.5,
                                    -1.25, 0.71, 2.0, 3.0, 4.0};
// Column voltage -> equivalent source voltage through one 2k7 pin into 10 kohm
// (the manual quotes sensitivities "including the 2.7 kohm patch pin").
constexpr double kPinRef = 10000.0 / 12700.0;
}  // namespace

double OutputChannel::levelDb(double knob) {
  knob = std::clamp(knob, 0.0, 10.0);
  const int i = std::min(static_cast<int>(knob), 9);
  const double f = knob - i;
  return kLevelTable[i] + f * (kLevelTable[i + 1] - kLevelTable[i]);
}

double OutputChannel::gainFromDb(double db, double floorDb) {
  const double limited = softMin(db, 0.0, 1.0);  // JFET fully off = maximum gain
  const double g = dbToGain(limited);
  const double fl = dbToGain(floorDb);
  return kMaxGain * std::sqrt(g * g + fl * fl);
}

void OutputChannel::prepare(double fs) {
  fs_ = fs;
  coupling_.setCutoff(kCouplingHz, fs);
  tone_.setCutoff(kToneCornerHz, fs);
  reset();
}

void OutputChannel::reset() {
  coupling_.reset();
  tone_.reset();
}

void OutputChannel::setTolerance(const Tolerance& t) {
  tol_ = t;
  gainOffsetDb_ = static_cast<float>(t.offset(tolkey::kOutGain + index_, 0.6));
  floorDb_ = static_cast<float>(kFloorDb + t.offset(tolkey::kOutFloor + index_, 4.0));
}

void OutputChannel::setControls(float filterKnob, float levelKnob) {
  const float p = std::clamp(filterKnob / 10.0f, 0.0f, 1.0f);
  // 0 = treble cut (lowpass), 5 = flat, 10 = bass cut (highpass). Direction: ASSUMPTION.
  wLow_ = std::min(1.0f, 2.0f * (1.0f - p));
  wHigh_ = std::min(1.0f, 2.0f * p);
  levelDb_ = static_cast<float>(levelDb(levelKnob));
}

float OutputChannel::process(float vin, float vcvColumn) {
  // Q12 emitter follower, then AC coupling.
  float x = softClip(vin, 11.0f, -8.0f);
  x = coupling_.process(x);
  // Tone: complementary low/high split; flat in the centre.
  const float lp = tone_.process(x);
  const float hp = x - lp;
  const float y = wLow_ * lp + wHigh_ * hp;
  // Level: knob + CV (dB domain), soft top limit, breakthrough floor.
  const double db = levelDb_ + gainOffsetDb_ + kCvDbPerVolt * (vcvColumn / kPinRef);
  const float g = static_cast<float>(gainFromDb(db, floorDb_));
  return softClip(y * g, kAmpClip, -kAmpClip);
}

PanCoefficients solvePanNetwork(double pan1Knob, double pan2Knob, double loadOhms) {
  // Nodes: 0 L1, 1 R1, 2 L2, 3 R2, 4 OUT_L, 5 OUT_R.
  // Channel i: Va -1k- Li, Va -1k- Ri, pot (1k) between Li and Ri with wiper grounded.
  // Knob 0 = fully left (Li free, Ri grounded). OUT_L mixes L1, L2 through 1k each.
  PanCoefficients pc{};
  for (int src = 0; src < 2; ++src) {
    double g[6][6]{}, cur[6]{};
    auto add = [&](int a, int b, double ohms) {
      const double gg = 1.0 / std::max(ohms, 0.5);
      if (a >= 0) g[a][a] += gg;
      if (b >= 0) g[b][b] += gg;
      if (a >= 0 && b >= 0) { g[a][b] -= gg; g[b][a] -= gg; }
    };
    const double pans[2] = {pan1Knob, pan2Knob};
    for (int ch = 0; ch < 2; ++ch) {
      const double va = ch == src ? 1.0 : 0.0;
      const int li = 2 * ch, ri = 2 * ch + 1;
      g[li][li] += 1.0 / 1000.0; cur[li] += va / 1000.0;
      g[ri][ri] += 1.0 / 1000.0; cur[ri] += va / 1000.0;
      const double t = std::clamp(pans[ch] / 10.0, 0.0, 1.0);
      add(li, -1, (1.0 - t) * 1000.0);  // knob 0: L to ground through the whole track
      add(ri, -1, t * 1000.0);
    }
    add(4, 0, 1000.0); add(4, 2, 1000.0);
    add(5, 1, 1000.0); add(5, 3, 1000.0);
    add(4, -1, loadOhms); add(5, -1, loadOhms);
    // Solve 6x6.
    for (int i = 0; i < 6; ++i) {
      int p = i;
      for (int k = i + 1; k < 6; ++k) if (std::abs(g[k][i]) > std::abs(g[p][i])) p = k;
      for (int j = 0; j < 6; ++j) std::swap(g[i][j], g[p][j]);
      std::swap(cur[i], cur[p]);
      for (int k = i + 1; k < 6; ++k) {
        const double f = g[k][i] / g[i][i];
        for (int j = i; j < 6; ++j) g[k][j] -= f * g[i][j];
        cur[k] -= f * cur[i];
      }
    }
    double v[6];
    for (int i = 5; i >= 0; --i) {
      double s = cur[i];
      for (int j = i + 1; j < 6; ++j) s -= g[i][j] * v[j];
      v[i] = s / g[i][i];
    }
    pc.kL[src] = v[4];
    pc.kR[src] = v[5];
  }
  return pc;
}

}  // namespace monza
