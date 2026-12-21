#pragma once
// The sound engine: everything between the host's audio and the host's output, in volts.
// Contents: pin matrix, output channels, meter, input amplifiers, joystick (stage 2),
// oscillators and noise (stage 3), filter/oscillator and ring modulator (stage 4),
// envelope shaper and spring reverb (stage 5).
// Modules not yet modelled present a silent source (0 V behind 300 ohm) on their rows.
#include <cstdint>
#include <functional>

#include "monza/envelope.h"
#include "monza/filter.h"
#include "monza/input_amp.h"
#include "monza/matrix.h"
#include "monza/noise.h"
#include "monza/vco.h"
#include "monza/key_sequencer.h"
#include "monza/meter.h"
#include "monza/output_channel.h"
#include "monza/ring_mod.h"
#include "monza/spring_reverb.h"
#include "monza/oversampler.h"
#include "monza/tolerance.h"

namespace monza {

struct EngineParams {
  // Knobs use the panel scale 0..10.
  float outFilter[2] = {5.0f, 5.0f};
  float outLevel[2] = {0.0f, 0.0f};
  float outPan[2] = {5.0f, 5.0f};
  float inLevel[2] = {0.0f, 0.0f};
  bool inMic[2] = {false, false};
  // Oscillators: dial / shape 0..10 for Osc 1, 2, 3.
  float oscDial[3] = {5.0f, 5.0f, 5.0f};
  float oscShape[3] = {5.0f, 5.0f, 5.0f};
  // Level pots (0..10) of each wave: Osc1 sine, Osc1 ramp, Osc2 pulse, Osc2 tri/ramp,
  // Osc3 square, Osc3 tri/ramp.
  float waveLevel[6] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
  float noiseColour = 5.0f, noiseLevel = 0.0f;
  float osc3Leak = 0.0f;                    // 0..1: factory defect (C70) leaking Osc 3 into Osc 2
  // Filter/oscillator: Frequency, Response and Level 0..10; slew = original C31 on the CV.
  float filterFreq = 5.0f, filterResponse = 0.0f, filterLevel = 0.0f;
  bool filterSlew = true;
  float ringLevel = 0.0f;                   // ring modulator output level 0..10
  // Envelope shaper: Attack, On, Decay, Off knobs 0..10; level pots of the signal (row 12) and
  // of the trapezoid (row 11); Attack button (held = pressed). Off 10 never recycles.
  float envAttack = 1.0f, envOn = 3.0f, envDecay = 5.0f, envOff = 10.0f;
  float envSignalLevel = 0.0f, envTrapezoidLevel = 0.0f;
  bool envTrigger = false;
  // Spring reverb: Mix knob (reverb starts to rise at 2) and Level (row 14).
  float reverbMix = 0.0f, reverbLevel = 0.0f;
  // KS (stage 7): keyboard and sequencer. The plugin derives the step time from the clock knob or the host tempo.
  float ksClockSeconds = 0.155f;
  bool ksSequencerOut = false;               // false = Realtime switch
  bool ksTrigger = true;                     // sixth bit of the memory opens the envelope
  float ksSpread = 5.0f;                     // Pitch Spread 0..10 (5 = 12 keys per octave)
  int ksBaseNote = 48;                       // MIDI note of the lowest KS key
  int ksTranspose = 0;                       // semitones from the transposition pads (0..14)
  bool ksToInputs = false;                   // KS pitch -> Input 1 row (8), dynamic -> Input 2 row (9), through their level pots
  float joyX = 0.0f, joyY = 0.0f;           // -1..1
  float joyRangeX = 10.0f, joyRangeY = 10.0f;
  bool meterControl = false;
  float tolerance = 0.0f;                   // 0..100 %
  int layout = 0;                           // LayoutId
};

class Engine {
 public:
  static constexpr int kOversample = Oversampler4::kFactor;
  static constexpr float kInputVoltsPerUnit = 1.0f;   // host 1.0 = 1 V at the input jacks
  static constexpr float kOutputUnitsPerVolt = 0.5f;  // 2 V peak at the signal outputs = 0 dBFS
  static constexpr double kJoystickVolts = 1.5;       // +-1.5 V: service manual spec table (13c5a8.pdf p.7) and Handbook
  static constexpr double kSourceDriveOhms = 300.0;   // module output stage behind its pot (ASSUMPTION)
  static constexpr double kLevelPotOhms = 5000.0;     // VR24/25/26/33 are 5K log
  static constexpr double kFeedbackOhms = 18000.0;    // R309 / R310 to rows 1-2
  static constexpr double kFeedbackHz = 5.7;          // 1 uF into ~28 kohm
  static constexpr double kPanelPotOhms = 5000.0;     // wave level pots VR13..VR21, VR26 (5K log)

  // Waves that can drive a matrix row.
  enum Wave { WO1Sine, WO1Ramp, WO2Pulse, WO2Tri, WO3Square, WO3Tri, WNoise, WFilter, WRing, WTrap, WEnvSig, WReverb, kWaves };

  Engine();
  void prepare(double hostRate);
  void reset();
  void setParams(const EngineParams& p);
  // Keyboard trigger of the envelope (stage 6): ORed with the Attack button.
  void setExternalGate(bool on) { extGate_ = on; }
  // KS keyboard and pads (thread: call from the audio thread, like setParams).
  void ksKeyDown(int key, float velocity = 0.8f) { ks_.keyDown(key, velocity); }
  void ksKeyUp(int key) { ks_.keyUp(key); }
  void ksRandom(bool held) { ks_.setRandom(held); }
  void ksRecord() { ks_.pressRecord(); }
  void ksPlay() { ks_.pressPlay(); }
  void ksStop() { ks_.pressStop(); }
  const KeySequencer& keySequencer() const { return ks_; }
  // MIDI pitch (stage 6): the note is added to the Stick Y row (16) as a control voltage.
  // Middle C (note 60) is 0 V and one octave is the Osc 1 sensitivity (0.32 V) at the pin
  // source, so through a white pin on an oscillator frequency column the pitch tracks 1 V/oct.
  // The EMF is compensated for the source resistance of row 16 (drive stage and pot) so that the
  // voltage that reaches the oscillator column is exactly one octave of Osc 1 per 12 semitones.
  void setMidiNote(int note) { midiOct_ = (note - 60) / 12.0; }
  const EngineParams& params() const { return params_; }

  void setPin(int r, int c, PinType t) { matrix_.setPin(r, c, t); }
  PinType pin(int r, int c) const { return matrix_.pin(r, c); }
  void clearPins() { matrix_.clearPins(); }
  void setToleranceSeed(uint64_t s);
  const MatrixLayout& layout() const { return *layout_; }

  // in* may be null (no sidechain). n host samples.
  void process(const float* inL, const float* inR, float* outL, float* outR, int n);

  float meterNeedle() const { return meter_.needle(); }
  static int latencySamples() { return Oversampler4::latencyHostSamples(); }
  double coreRate() const { return coreRate_; }

  // Test hook: drive a row with a generator f(t) (EMF in volts, t in seconds at core rate)
  // behind rth ohms. Pass an empty function to remove.
  void setTestSource(int row, std::function<float(double)> f, double rth);
  // Run at core rate without the oversampler (tests): returns the signal outputs in volts.
  void processCore(const float* in1Volts, const float* in2Volts, float* outLVolts,
                   float* outRVolts, int nCore);

  float lastAmp(int ch) const { return amp_[ch]; }
  const Vco& osc(int i) const { return osc_[i]; }
  const Filter& filter() const { return filter_; }
  const Envelope& envelope() const { return env_; }
  float lastWave(int w) const { return wave_[w]; }
  float lastColumn(int c) const { return vcol_[c]; }
  float lastRow(int r) const { return vth_[r]; }

 private:
  void updateControls(int nCoreSamples);
  void coreSample(float in1, float in2, float& outL, float& outR);

  double hostRate_ = 48000.0, coreRate_ = 192000.0;
  EngineParams params_;
  const MatrixLayout* layout_;
  int layoutIdx_ = -1;
  Tolerance tol_;
  PinMatrix matrix_;
  OutputChannel out_[2];
  Vco osc_[3] = {Vco(Vco::Kind::Osc1), Vco(Vco::Kind::Osc2), Vco(Vco::Kind::Osc3)};
  Noise noise_;
  Filter filter_;
  RingMod ring_;
  Envelope env_;
  SpringReverb reverb_;
  bool extGate_ = false;
  KeySequencer ks_;
  Smoother sOscDial_[3], sOscShape_[3], sWaveLevel_[6], sNoiseColour_, sNoiseLevel_;
  Smoother sFiltFreq_, sFiltResp_, sFiltLevel_, sRingLevel_;
  Smoother sEnv_[4], sEnvSigLevel_, sEnvTrapLevel_, sRevMix_, sRevLevel_;
  float wave_[kWaves] = {};
  double waveWiper_[kWaves] = {};
  // Per row: up to two waves feeding it, with their Thevenin coefficients.
  int rowWave_[kMatrixSize][2] = {};
  float rowK_[kMatrixSize][2] = {};
  uint64_t seed_ = 1;
  InputAmp in_[2];
  Meter meter_;
  Oversampler4 upL_, upR_, downL_, downR_;

  // Smoothed knobs (updated per control block).
  Smoother sFilter_[2], sLevel_[2], sPan_[2], sInLevel_[2], sJoyX_, sJoyY_, sRangeX_, sRangeY_;
  bool smoothersPrimed_ = false;
  PanCoefficients panCur_{}, panInc_{};
  double inWiper_[2] = {0.0, 0.0};
  float joyV_[2] = {0.0f, 0.0f};
  float midiPitchV_ = 0.0f;
  float ksInV_[2] = {0.0f, 0.0f};   // KS outputs offered to the input amp rows (EMF, before the level pots)
  double midiOct_ = 0.0;

  OnePoleHP fbHp_[2];
  float amp_[2] = {0.0f, 0.0f};
  float fb_[2] = {0.0f, 0.0f};
  float vth_[kMatrixSize] = {};
  float vcol_[kMatrixSize] = {};
  int rowOfSrc_[static_cast<int>(RowSrc::Count)];
  int colOfDst_[static_cast<int>(ColDst::Count)];

  std::function<float(double)> testSrc_[kMatrixSize];
  double testRth_[kMatrixSize] = {};
  double t_ = 0.0;
};

}  // namespace monza
