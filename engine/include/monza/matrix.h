#pragma once
// 16 x 16 pin matrix modelled as a resistive network (no buffers):
//  - each row is a Thevenin source: the module's voltage behind its output resistance
//    (mostly the level pot, 300 ohm to ~1.5 kohm depending on the knob);
//  - each pin is a resistor (2k7 white/red, larger for green);
//  - each column is a module input with its input resistance (10 kohm) to ground.
// Several pins in one column load each other, and several pins in one row load the source.
// The network is linear, so it is solved only when a pin or a source resistance changes,
// giving a 16 x 16 gain matrix (row EMF -> column voltage) applied per sample.
#include <cstdint>
#include "monza/tolerance.h"

namespace monza {

constexpr int kMatrixSize = 16;
// Column voltage produced by 1 V of source EMF through one 2k7 pin into a 10 kohm input.
// The manual's CV sensitivities (0.32 V/oct ...) are quoted "including the 2.7 kohm pin".
constexpr double kPinReference = 10000.0 / 12700.0;

enum class PinType : uint8_t { None = 0, White = 1, Red = 2, Green = 3 };

// Who drives each row (sources) and who listens to each column (destinations).
enum class RowSrc : uint8_t {
  None, OutCh1, OutCh2, Osc1, Osc2, Osc1Sine, Osc1Ramp, Osc2Square, Osc2Tri,
  Osc3Square, Osc3Tri, Noise, In1, In2, Filter, Trapezoid, EnvSignal, Ring, Reverb,
  JoyX, JoyY, Count
};
enum class ColDst : uint8_t {
  None, Out1, Meter, Out2, EnvIn, RingA, RingB, ReverbIn, FilterIn, Osc1CV, Osc2CV,
  Osc3CV, DecayCV, ReverbMixCV, FilterCV, Out1LevelCV, Out2LevelCV, Count
};

// The map is data, so a layout can be corrected by editing one table (matrix.cpp).
struct MatrixLayout {
  const char* name;
  RowSrc rows[kMatrixSize];
  ColDst cols[kMatrixSize];
  const char* rowLabels[kMatrixSize];
  const char* colLabels[kMatrixSize];
};

enum class LayoutId : int { Synthi = 0, Mk1 = 1 };
const MatrixLayout& matrixLayout(LayoutId id);
int rowOf(const MatrixLayout& l, RowSrc s);  // -1 if absent
int colOf(const MatrixLayout& l, ColDst d);  // -1 if absent

struct PinValues {
  double white = 2700.0, red = 2700.0;
  // Green pin: value not documented. Default gives 0.66 x the white-pin transfer into
  // 10 kohm (the figure used by iVCS3). ASSUMPTION, see docs/pendencias.md.
  double green = 9240.0;
  double whiteTol = 0.05, redTol = 0.02, greenTol = 0.05;
};

class PinMatrix {
 public:
  PinMatrix();

  void setPin(int r, int c, PinType t);
  PinType pin(int r, int c) const { return pins_[r][c]; }
  void clearPins();

  void setSourceResistance(int r, double ohms);
  void setInputResistance(int c, double ohms);
  void setPinValues(const PinValues& v);
  void setTolerance(const Tolerance& t);

  double pinResistance(int r, int c) const;

  void solveNow();                 // jump to the solved gains (no ramp)
  void beginBlock(int nSamples);   // if something changed: solve and ramp over nSamples
  void process(const float* vth, float* vcol);  // one sample: 16 row EMFs -> 16 column volts

  double solvedGain(int c, int r) const { return target_[c][r]; }
  bool rowHasPin(int r) const;

 private:
  void solve(double out[kMatrixSize][kMatrixSize]) const;
  void rebuildActive();

  PinType pins_[kMatrixSize][kMatrixSize]{};
  double rs_[kMatrixSize];
  double rin_[kMatrixSize];
  PinValues values_;
  Tolerance tol_;
  bool dirty_ = true;
  double target_[kMatrixSize][kMatrixSize]{};
  float cur_[kMatrixSize][kMatrixSize]{};
  float inc_[kMatrixSize][kMatrixSize]{};
  int rampLeft_ = 0;
  int activeRows_[kMatrixSize]{}, nActiveRows_ = 0;
  int activeCols_[kMatrixSize]{}, nActiveCols_ = 0;
};

}  // namespace monza
