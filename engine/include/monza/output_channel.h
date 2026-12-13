#pragma once
// Output channel (board A, 13c5a8.pdf PDF p.11): input follower (Q12, 10 kohm input) ->
// one-knob tone control -> JFET level control (Q14/Q18 2N5163) with CV summer -> 1 W
// amplifier (741 + germanium output). The amplifier output feeds the matrix row (via
// 18 kohm + 1 uF) and the pan network to the stereo signal outputs.
//
// Modelled from the schematic: 10 kohm input, AC coupling, tone corner (2k7 / 47 nF),
// pan network (1 kohm resistors, 1 kohm pan pot), row feedback 18 kohm + 1 uF.
// Calibrated (internal topology of the JFET stage not resolved from the scan): the level
// law, fitted to the factory points (level 5 -> ~1 Vpp; level 0 -> <= 5 mVpp breakthrough;
// clipping reached around level 6) and to the 15 dB/V average CV sensitivity (Handbook).
#include "monza/tolerance.h"
#include "monza/util.h"

namespace monza {

class OutputChannel {
 public:
  static constexpr double kMaxGain = 9.6;            // calibrated: Osc 1 ramp (real row, ~1.6 kohm) -> level 5 -> ~1 Vpp
  static constexpr double kFloorDb = -62.0;          // breakthrough at level 0 (PR4 trimmed)
  static constexpr double kCvDbPerVolt = 15.0;       // Handbook: "level 15 dB/V average"
  static constexpr double kToneCornerHz = 1254.0;    // 1 / (2 pi 2k7 47 nF)
  static constexpr double kCouplingHz = 3.7;         // C16 16 uF into 2k7
  static constexpr float kAmpClip = 7.0f;            // ~14 Vpp swing (10 Vpp into 50 ohm phones)

  void prepare(double fs);
  void reset();
  void setIndex(int ch) { index_ = ch; }
  void setTolerance(const Tolerance& t);
  // Knobs 0..10 (already smoothed by the caller).
  void setControls(float filterKnob, float levelKnob);

  // vin: column voltage at the channel input; vcvColumn: voltage at its level-CV column.
  // Returns the amplifier output in volts.
  float process(float vin, float vcvColumn);

  // Level law before the top limit, dB relative to kMaxGain.
  static double levelDb(double knob);
  // Linear gain for a given total control (dB before limit), including the top soft limit.
  static double gainFromDb(double dbBeforeLimit, double floorDb);

 private:
  double fs_ = 192000.0;
  int index_ = 0;
  Tolerance tol_;
  float levelDb_ = -80.0f;
  float wLow_ = 1.0f, wHigh_ = 1.0f;
  float gainOffsetDb_ = 0.0f, floorDb_ = static_cast<float>(kFloorDb);
  OnePoleHP coupling_;
  OnePoleLP tone_;
};

// Passive pan network to the two signal outputs (both channels mixed through 1 kohm).
// Linear: OUT_L = kL[0]*Va1 + kL[1]*Va2, OUT_R = kR[0]*Va1 + kR[1]*Va2.
struct PanCoefficients { double kL[2]; double kR[2]; };
PanCoefficients solvePanNetwork(double pan1Knob, double pan2Knob, double loadOhms = 100000.0);

}  // namespace monza
