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
  for (int i = 0; i < 3; ++i) osc_[i].setIndex(i);
  setParams(params_);
}

void Engine::prepare(double hostRate) {
  hostRate_ = hostRate;
  coreRate_ = hostRate * kOversample;
  for (auto& o : out_) o.prepare(coreRate_);
  for (auto& i : in_) i.prepare(coreRate_);
  meter_.prepare(coreRate_);
  for (auto& o : osc_) o.prepare(coreRate_);
  noise_.prepare(coreRate_, seed_);
  filter_.prepare(coreRate_);
  ring_.prepare(coreRate_);
  env_.prepare(coreRate_);
  reverb_.prepare(coreRate_);
  for (auto& h : fbHp_) h.setCutoff(kFeedbackHz, coreRate_);
  const double ctlRate = hostRate / kControlBlockHost;
  for (int i = 0; i < 2; ++i) {
    sFilter_[i].setTime(kKnobSmoothSec, ctlRate);
    sLevel_[i].setTime(kKnobSmoothSec, ctlRate);
    sPan_[i].setTime(kKnobSmoothSec, ctlRate);
    sInLevel_[i].setTime(kKnobSmoothSec, ctlRate);
  }
  for (int i = 0; i < 3; ++i) { sOscDial_[i].setTime(kKnobSmoothSec, ctlRate); sOscShape_[i].setTime(kKnobSmoothSec, ctlRate); }
  for (auto& s : sWaveLevel_) s.setTime(kKnobSmoothSec, ctlRate);
  sNoiseColour_.setTime(kKnobSmoothSec, ctlRate);
  sNoiseLevel_.setTime(kKnobSmoothSec, ctlRate);
  sFiltFreq_.setTime(kKnobSmoothSec, ctlRate);
  sFiltResp_.setTime(kKnobSmoothSec, ctlRate);
  sFiltLevel_.setTime(kKnobSmoothSec, ctlRate);
  sRingLevel_.setTime(kKnobSmoothSec, ctlRate);
  for (auto& s : sEnv_) s.setTime(kKnobSmoothSec, ctlRate);
  sEnvSigLevel_.setTime(kKnobSmoothSec, ctlRate);
  sEnvTrapLevel_.setTime(kKnobSmoothSec, ctlRate);
  sRevMix_.setTime(kKnobSmoothSec, ctlRate);
  sRevLevel_.setTime(kKnobSmoothSec, ctlRate);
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
  for (auto& o : osc_) o.reset();
  noise_.prepare(coreRate_, seed_);
  filter_.reset();
  ring_.reset();
  env_.reset();
  reverb_.reset();
  for (float& w : wave_) w = 0.0f;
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
  for (auto& o : osc_) o.setTolerance(tol_);
  filter_.setTolerance(tol_);
  ring_.setTolerance(tol_);
  env_.setTolerance(tol_);
  reverb_.setTolerance(tol_);
  in_[0].setMic(p.inMic[0]);
  in_[1].setMic(p.inMic[1]);
  meter_.setControlMode(p.meterControl);
}

void Engine::setToleranceSeed(uint64_t s) {
  seed_ = s;
  tol_.setSeed(s);
  setParams(params_);
}

void Engine::setTestSource(int row, std::function<float(double)> f, double rth) {
  testSrc_[row] = std::move(f);
  testRth_[row] = rth;
}

void Engine::updateControls(int nCore) {
  const EngineParams& p = params_;
  ks_.setClockSeconds(p.ksClockSeconds);
  ks_.setSequencerOutput(p.ksSequencerOut);
  ks_.setTriggerEnabled(p.ksTrigger);
  ks_.setTranspose(p.ksTranspose);
  ks_.advance(nCore / coreRate_);
  if (!smoothersPrimed_) {
    for (int i = 0; i < 2; ++i) {
      sFilter_[i].reset(p.outFilter[i]); sLevel_[i].reset(p.outLevel[i]);
      sPan_[i].reset(p.outPan[i]); sInLevel_[i].reset(p.inLevel[i]);
    }
    for (int i = 0; i < 3; ++i) { sOscDial_[i].reset(p.oscDial[i]); sOscShape_[i].reset(p.oscShape[i]); }
    for (int k = 0; k < 6; ++k) sWaveLevel_[k].reset(p.waveLevel[k]);
    sNoiseColour_.reset(p.noiseColour); sNoiseLevel_.reset(p.noiseLevel);
    sFiltFreq_.reset(p.filterFreq); sFiltResp_.reset(p.filterResponse);
    sFiltLevel_.reset(p.filterLevel); sRingLevel_.reset(p.ringLevel);
    sEnv_[0].reset(p.envAttack); sEnv_[1].reset(p.envOn); sEnv_[2].reset(p.envDecay); sEnv_[3].reset(p.envOff);
    sEnvSigLevel_.reset(p.envSignalLevel); sEnvTrapLevel_.reset(p.envTrapezoidLevel);
    sRevMix_.reset(p.reverbMix); sRevLevel_.reset(p.reverbLevel);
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
  // MIDI pitch on row 16: EMF so that the column sees oct * sens * kPinReference (1 oct = 1 oct at Osc 1).
  // Column = EMF * 10k / (2k7 + rs + 10k) = EMF * kPinReference / (1 + rs / 12.7k).
  double pitchOct = midiOct_;           // MIDI note, or the KS when it is driving the pitch
  if (ks_.driving()) pitchOct = (p.ksBaseNote + ks_.pitchSemis() - 60.0) / 12.0 * (0.5 + p.ksSpread / 10.0);
  midiPitchV_ = static_cast<float>(pitchOct * Vco::sensitivity(Vco::Kind::Osc1) *
                                   (1.0 + potOutputResistance(kLevelPotOhms, ry, kSourceDriveOhms) / 12700.0));
  // KS outputs to the input amps (Handbook: rows 8 and 9, through the Input level pots, which scale them).
  // Pitch: at Input level 10 one octave of Osc 1 per 12 semitones (like row 16); dynamic: 0..2.5 V (ASSUMPTION,
  // the input amp control range).
  ksInV_[0] = (p.ksToInputs && ks_.driving())
                  ? static_cast<float>(((p.ksBaseNote + ks_.pitchSemis() - 60.0) / 12.0 * (0.5 + p.ksSpread / 10.0)) *
                                       Vco::sensitivity(Vco::Kind::Osc1) * (1.0 + kSourceDriveOhms / 12700.0))
                  : 0.0f;
  ksInV_[1] = p.ksToInputs ? ks_.dynamic() * 2.5f : 0.0f;

  // Oscillators, noise and the level pots that feed the matrix rows.
  for (int i = 0; i < 3; ++i)
    osc_[i].setControls(sOscDial_[i].next(p.oscDial[i]), sOscShape_[i].next(p.oscShape[i]), nCore);
  noise_.setColour(sNoiseColour_.next(p.noiseColour));
  for (int k = 0; k < 6; ++k) waveWiper_[k] = logTaper(sWaveLevel_[k].next(p.waveLevel[k]) / 10.0);
  waveWiper_[WNoise] = logTaper(sNoiseLevel_.next(p.noiseLevel) / 10.0);
  filter_.setControls(sFiltFreq_.next(p.filterFreq), sFiltResp_.next(p.filterResponse), p.filterSlew, nCore);
  waveWiper_[WFilter] = logTaper(sFiltLevel_.next(p.filterLevel) / 10.0);  // VR1 5K log
  waveWiper_[WRing] = logTaper(sRingLevel_.next(p.ringLevel) / 10.0);      // VR6 5K log
  env_.setControls(sEnv_[0].next(p.envAttack), sEnv_[1].next(p.envOn), sEnv_[2].next(p.envDecay), sEnv_[3].next(p.envOff));
  env_.setGate(p.envTrigger || extGate_ || ks_.gate());
  waveWiper_[WEnvSig] = logTaper(sEnvSigLevel_.next(p.envSignalLevel) / 10.0);   // VR11 5K log
  waveWiper_[WTrap] = logTaper(sEnvTrapLevel_.next(p.envTrapezoidLevel) / 10.0); // VR12 5K log
  reverb_.setMix(sRevMix_.next(p.reverbMix));                                    // VR5 10K lin
  waveWiper_[WReverb] = logTaper(sRevLevel_.next(p.reverbLevel) / 10.0);         // VR4 5K log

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
    rowWave_[r][0] = rowWave_[r][1] = -1;
    rowK_[r][0] = rowK_[r][1] = 0.0f;
    // Wave rows. Synthi layout sums sine+ramp (Osc 1) and pulse+tri (Osc 2) through series
    // resistors (R292 3K3 / R293 2K7; R294 / R295 2K7): each level pot loads the other branch.
    auto single = [&](int w) {
      rowWave_[r][0] = w;
      rowK_[r][0] = static_cast<float>(waveWiper_[w]);
      rs = kSourceDriveOhms + potOutputResistance(kPanelPotOhms, waveWiper_[w], 0.0);
    };
    auto pair = [&](int wa, double sa, int wb, double sb) {
      const double d = kSourceDriveOhms;
      const double ra = d + potOutputResistance(kPanelPotOhms, waveWiper_[wa], 0.0) + sa;
      const double rb = d + potOutputResistance(kPanelPotOhms, waveWiper_[wb], 0.0) + sb;
      const double ga = 1.0 / ra, gb = 1.0 / rb;
      // Nominal levels are read at the row with the other level pot at 0: compensate that loading.
      const double compA = 1.0 + (d + sa) / (d + sb), compB = 1.0 + (d + sb) / (d + sa);
      rowWave_[r][0] = wa; rowWave_[r][1] = wb;
      rowK_[r][0] = static_cast<float>(waveWiper_[wa] * compA * ga / (ga + gb));
      rowK_[r][1] = static_cast<float>(waveWiper_[wb] * compB * gb / (ga + gb));
      rs = 1.0 / (ga + gb);
    };
    switch (layout_->rows[r]) {
      case RowSrc::Osc1: pair(WO1Sine, 2700.0, WO1Ramp, 3300.0); break;
      case RowSrc::Osc2: pair(WO2Pulse, 2700.0, WO2Tri, 2700.0); break;
      case RowSrc::Osc1Sine: single(WO1Sine); break;
      case RowSrc::Osc1Ramp: single(WO1Ramp); break;
      case RowSrc::Osc2Square: single(WO2Pulse); break;
      case RowSrc::Osc2Tri: single(WO2Tri); break;
      case RowSrc::Osc3Square: single(WO3Square); break;
      case RowSrc::Osc3Tri: single(WO3Tri); break;
      case RowSrc::Noise: single(WNoise); break;
      case RowSrc::Filter: single(WFilter); break;
      case RowSrc::Ring: single(WRing); break;
      case RowSrc::Trapezoid: single(WTrap); break;
      case RowSrc::EnvSignal: single(WEnvSig); break;
      case RowSrc::Reverb: single(WReverb); break;
      default: break;
    }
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
  // 0. Oscillators and noise. CV comes from the previous sample's column voltages.
  auto colPrev = [&](ColDst d) {
    const int c = colOfDst_[static_cast<int>(d)];
    return c < 0 ? 0.0f : vcol_[c];
  };
  const Vco::Out o3 = osc_[2].process(colPrev(ColDst::Osc3CV));
  osc_[1].setExtraOctaves(params_.osc3Leak * 0.02f * (o3.b / 3.0f));  // ASSUMPTION: magnitude
  const Vco::Out o1 = osc_[0].process(colPrev(ColDst::Osc1CV));
  const Vco::Out o2 = osc_[1].process(colPrev(ColDst::Osc2CV));
  wave_[WO1Sine] = o1.a; wave_[WO1Ramp] = o1.b;
  wave_[WO2Pulse] = o2.a; wave_[WO2Tri] = o2.b;
  wave_[WO3Square] = o3.a; wave_[WO3Tri] = o3.b;
  wave_[WNoise] = noise_.process();
  wave_[WFilter] = filter_.process(colPrev(ColDst::FilterIn), colPrev(ColDst::FilterCV));
  wave_[WRing] = ring_.process(colPrev(ColDst::RingA), colPrev(ColDst::RingB));
  wave_[WTrap] = env_.process(colPrev(ColDst::DecayCV));
  wave_[WEnvSig] = env_.modulate(colPrev(ColDst::EnvIn));
  wave_[WReverb] = reverb_.process(colPrev(ColDst::ReverbIn), colPrev(ColDst::ReverbMixCV));

  // 1. Row sources (EMF behind the resistance set in updateControls).
  float src[static_cast<int>(RowSrc::Count)] = {};
  src[static_cast<int>(RowSrc::OutCh1)] = fb_[0];
  src[static_cast<int>(RowSrc::OutCh2)] = fb_[1];
  src[static_cast<int>(RowSrc::In1)] = static_cast<float>((in_[0].process(in1) + ksInV_[0]) * inWiper_[0]);
  src[static_cast<int>(RowSrc::In2)] = static_cast<float>((in_[1].process(in2) + ksInV_[1]) * inWiper_[1]);
  src[static_cast<int>(RowSrc::JoyX)] = joyV_[0];
  src[static_cast<int>(RowSrc::JoyY)] = joyV_[1] + midiPitchV_;
  for (int r = 0; r < kMatrixSize; ++r) {
    if (testSrc_[r]) { vth_[r] = testSrc_[r](t_); continue; }
    if (rowWave_[r][0] >= 0) {
      float v = rowK_[r][0] * wave_[rowWave_[r][0]];
      if (rowWave_[r][1] >= 0) v += rowK_[r][1] * wave_[rowWave_[r][1]];
      vth_[r] = v;
    } else {
      vth_[r] = src[static_cast<int>(layout_->rows[r])];
    }
  }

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
