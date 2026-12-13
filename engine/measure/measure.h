#pragma once
// Measurements of the engine against the factory targets (EMS SM.pdf, Handbook).
// Shared by the Catch2 tests and by tools/medicoes (which writes docs/medicoes.md).
#include <string>
#include <vector>

namespace monza::measure {

struct Row {
  std::string block;     // e.g. "Saídas"
  std::string item;      // what is measured
  std::string target;    // target with tolerance, as text
  std::string source;    // where the target comes from
  double value;          // measured
  std::string unit;
  double lo, hi;         // pass window
  bool pass() const { return value >= lo && value <= hi; }
};

// --- signal helpers ---
double vpp(const std::vector<float>& x, size_t from);
double goertzelAmp(const std::vector<float>& x, size_t from, double freq, double fs);
double thd(const std::vector<float>& x, size_t from, double f0, double fs, int nHarm = 9);

// --- individual measurements ---
struct OutPair { double left, right; };
// Factory set-up: full-level Osc 1 ramp (1.5 Vpp, 261 Hz) pinned to both output channels.
OutPair outputLevelVpp(double level, double tolerancePct = 0.0, unsigned seed = 1);
// Channel 1 hard left, channel 2 hard right: ratio of the two channels (1.0 = equal).
double outputTrackingRatio(double level, double tolerancePct, unsigned seed);
// Largest signal-output Vpp with THD < 1 %, sine into both channels, level 6.
double outputMaxBeforeClipVpp();
// Gain (dB) of output channel 1 at freq for a filter knob, relative to the knob at 5.
double outputToneDb(double filterKnob, double freq);
// Level change (dB) produced by +1 V on the level-CV column (one pin, joystick), level 3.
double outputCvDbPerVolt();
// Input amplifier output Vpp for a 1 kHz sine of vppIn.
double inputAmpVpp(bool mic, double vppIn);
// Joystick row EMF at full deflection, range 10.
double joystickVolts();
// Meter needle after settling: control mode with a DC source, signal mode with a sine (Vpp).
double meterControl(double volts);
double meterSignal(double vppSine);

std::vector<Row> factoryTable();

}  // namespace monza::measure
