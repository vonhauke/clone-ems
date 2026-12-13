#include "monza/engine.h"

#include <algorithm>
#include <cmath>

namespace monza {

namespace {
constexpr int kControlBlockHost = 32;   // control-rate update every 32 host samples
constexpr double kKnobSmoothSec = 0.010;
}  // namespace

Engine::Engine() : layout_(&matrixLayout(LayoutId::Synthi)) {
  for (int i = 0; i < 2; ++i) { out_[i].setIndex(i); in_[i].setIndex(i); }
  setParams(params_);
}

void Engine::prepare(double hostRate) {
  hostRate_ = hostRate;
  coreRate_ = hostRate * kOversample;
  for (auto& o : out_) o.prepare(coreRate_);
  for (auto& i : in_) i.prepare(coreRate_);
  meter_.prepare(coreRate_);
  for (auto& h : fbHp_) h.setCutoff(kFeedbackHz, coreRate_);
  const double ctlRate = hostRate / kControlBlockHost;
  for (int i = 0; i < 2; ++i) {
    sFilter_[i].setTime(kKnobSmoothSec, ctlRate);
    sLevel_[i].setTime(kKnobSmoothSec, ctlRate);
    sPan_[i].setTime(kKnobSmoothSec, ctlRate);
    sInLevel_[i].setTime(kKnobSmoothSec, ctlRate);
  }
  sJoyX_.setTime(kKnobSmoothSec, ctlRate);
  sJoyY_.setTime(kKnobSmoothSec, ctlRate);
  sRangeX_.setTime(kKnobSmoothSec, ctlRate);
  sRangeY_.setTime(kKnobSmoothSec, ctlRate);
  reset();
}

void Engine::reset() {
  for (auto& o : out_) o.reset();
  for (auto& i : in_) i.reset();
  meter_.reset();
  for (auto& h : fbHp_) h.reset();
  upL_.reset(); upR_.reset(); downL_.reset(); downR_.reset();
  amp_[0] = amp_[1] = fb_[0] = fb_[1] = 0.0f;
  for (float& v : vth_) v = 0.0f;
  for (float& v : vcol_) v = 0.0f;
  smoothersPrimed_ = false;
  t_ = 0.0;
  updateControls(0);
  matrix_.solveNow();
}

void Engine::setParams(const EngineParams& p) {
  params_ = p;
  if (p.layout != layoutIdx_) {
    layoutIdx_ = p.layout;
    layout_ = &matrixLayout(static_cast<LayoutId>(p.layout));
    for (int s = 0; s < static_cast<int>(RowSrc::Count); ++s) rowOfSrc_[s] = rowOf(*layout_, static_cast<RowSrc>(s));
    for (int d = 0; d < static_cast<int>(ColDst::Count); ++d) colOfDst_[d] = colOf(*layout_, static_cast<ColDst>(d));
  }
  tol_.setAmount(p.tolerance / 100.0f);
  matrix_.setTolerance(tol_);
  for (auto& o : out_) o.setTolerance(tol_);
  for (auto& i : in_) i.setTolerance(tol_);
  in_[0].setMic(p.inMic[0]);
  in_[1].setMic(p.inMic[1]);
  meter_.setControlMode(p.meterControl);
}

void Engine::setToleranceSeed(uint64_t s) {
  tol_.setSeed(s);
  setParams(params_);
}

void Engine::setTestSource(int row, std::function<float(double)> f, double rth) {
  testSrc_[row] = std::move(f);
  testRth_[row] = rth;
}

void Engine::updateControls(int nCore) {
  const EngineParams& p = params_;
  if (!smoothersPrimed_) {
    for (int i = 0; i < 2; ++i) {
      sFilter_[i].reset(p.outFilter[i]); sLevel_[i].reset(p.outLevel[i]);
      sPan_[i].reset(p.outPan[i]); sInLevel_[i].reset(p.inLevel[i]);
    }
    sJoyX_.reset(p.joyX); sJoyY_.reset(p.joyY);
    sRangeX_.reset(p.joyRangeX); sRangeY_.reset(p.joyRangeY);
    smoothersPrimed_ = true;
  }
  for (int i = 0; i < 2; ++i) {
    out_[i].setControls(sFilter_[i].next(p.outFilter[i]), sLevel_[i].next(p.outLevel[i]));
    inWiper_[i] = logTaper(sInLevel_[i].next(p.inLevel[i]) / 10.0);
  }
  const double rx = std::clamp(sRangeX_.next(p.joyRangeX) / 10.0f, 0.0f, 1.0f);  // linear pot (ASSUMPTION)
  const double ry = std::clamp(sRangeY_.next(p.joyRangeY) / 10.0f, 0.0f, 1.0f);
  joyV_[0] = static_cast<float>(kJoystickVolts * std::clamp(sJoyX_.next(p.joyX), -1.0f, 1.0f) * rx);
  joyV_[1] = static_cast<float>(kJoystickVolts * std::clamp(sJoyY_.next(p.joyY), -1.0f, 1.0f) * ry);

  // Pan network: ramp the coefficients across the control block.
  const PanCoefficients target = solvePanNetwork(sPan_[0].next(p.outPan[0]), sPan_[1].next(p.outPan[1]));
  if (nCore > 0) {
    for (int k = 0; k < 2; ++k) {
      panInc_.kL[k] = (target.kL[k] - panCur_.kL[k]) / nCore;
      panInc_.kR[k] = (target.kR[k] - panCur_.kR[k]) / nCore;
    }
  } else {
    panCur_ = target;
    panInc_ = PanCoefficients{};
  }

  // Source resistances seen by the matrix.
  for (int r = 0; r < kMatrixSize; ++r) {
    double rs = kSourceDriveOhms;
    if (testSrc_[r]) {
      rs = testRth_[r];
    } else {
      switch (layout_->rows[r]) {
        case RowSrc::OutCh1: case RowSrc::OutCh2: rs = kFeedbackOhms; break;
        case RowSrc::In1: rs = potOutputResistance(kLevelPotOhms, inWiper_[0], kSourceDriveOhms); break;
        case RowSrc::In2: rs = potOutputResistance(kLevelPotOhms, inWiper_[1], kSourceDriveOhms); break;
        case RowSrc::JoyX: rs = potOutputResistance(kLevelPotOhms, rx, kSourceDriveOhms); break;
        case RowSrc::JoyY: rs = potOutputResistance(kLevelPotOhms, ry, kSourceDriveOhms); break;
        default: break;
      }
    }
    matrix_.setSourceResistance(r, rs);
  }
  matrix_.beginBlock(nCore);
}

void Engine::coreSample(float in1, float in2, float& outL, float& outR) {
  // 1. Row sources (EMF behind the resistance set in updateControls).
  float src[static_cast<int>(RowSrc::Count)] = {};
  src[static_cast<int>(RowSrc::OutCh1)] = fb_[0];
  src[static_cast<int>(RowSrc::OutCh2)] = fb_[1];
  src[static_cast<int>(RowSrc::In1)] = static_cast<float>(in_[0].process(in1) * inWiper_[0]);
  src[static_cast<int>(RowSrc::In2)] = static_cast<float>(in_[1].process(in2) * inWiper_[1]);
  src[static_cast<int>(RowSrc::JoyX)] = joyV_[0];
  src[static_cast<int>(RowSrc::JoyY)] = joyV_[1];
  for (int r = 0; r < kMatrixSize; ++r)
    vth_[r] = testSrc_[r] ? testSrc_[r](t_) : src[static_cast<int>(layout_->rows[r])];

  // 2. Matrix.
  matrix_.process(vth_, vcol_);
  auto col = [&](ColDst d) {
    const int c = colOfDst_[static_cast<int>(d)];
    return c < 0 ? 0.0f : vcol_[c];
  };

  // 3. Destinations.
  amp_[0] = out_[0].process(col(ColDst::Out1), col(ColDst::Out1LevelCV));
  amp_[1] = out_[1].process(col(ColDst::Out2), col(ColDst::Out2LevelCV));
  fb_[0] = fbHp_[0].process(amp_[0]);  // used by rows 1-2 on the next sample
  fb_[1] = fbHp_[1].process(amp_[1]);
  meter_.process(col(ColDst::Meter));

  outL = static_cast<float>(panCur_.kL[0] * amp_[0] + panCur_.kL[1] * amp_[1]);
  outR = static_cast<float>(panCur_.kR[0] * amp_[0] + panCur_.kR[1] * amp_[1]);
  for (int k = 0; k < 2; ++k) { panCur_.kL[k] += panInc_.kL[k]; panCur_.kR[k] += panInc_.kR[k]; }
  t_ += 1.0 / coreRate_;
}

void Engine::process(const float* inL, const float* inR, float* outL, float* outR, int n) {
  int done = 0;
  while (done < n) {
    const int m = std::min(kControlBlockHost, n - done);
    updateControls(m * kOversample);
    for (int i = done; i < done + m; ++i) {
      float a[kOversample], b[kOversample], oL[kOversample], oR[kOversample];
      upL_.upsample(inL ? inL[i] * kInputVoltsPerUnit : 0.0f, a);
      upR_.upsample(inR ? inR[i] * kInputVoltsPerUnit : 0.0f, b);
      for (int k = 0; k < kOversample; ++k) coreSample(a[k], b[k], oL[k], oR[k]);
      outL[i] = downL_.downsample(oL) * kOutputUnitsPerVolt;
      outR[i] = downR_.downsample(oR) * kOutputUnitsPerVolt;
    }
    done += m;
  }
}

void Engine::processCore(const float* in1, const float* in2, float* outL, float* outR, int nCore) {
  const int block = kControlBlockHost * kOversample;
  int done = 0;
  while (done < nCore) {
    const int m = std::min(block, nCore - done);
    updateControls(m);
    for (int i = done; i < done + m; ++i)
      coreSample(in1 ? in1[i] : 0.0f, in2 ? in2[i] : 0.0f, outL[i], outR[i]);
    done += m;
  }
}

}  // namespace monza
