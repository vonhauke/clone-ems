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

// --- stage 3: oscillators and noise ---
// Frequency (Hz) of an oscillator at a dial setting, measured from the waveform (zero crossings)
// for f >= 20 Hz, from the phase increment below that.
double oscFrequency(int osc, double dial, double tolerancePct = 0.0, unsigned seed = 1, float cvColumnVolts = 0.0f);
// Peak-to-peak level (V) of wave a (0) or b (1) of an oscillator at shape 5 unless given.
double oscVpp(int osc, int wave, double shape = 5.0);
// THD of Osc 1's sine at a shape setting.
double osc1SineThd(double shape);
// Duty cycle (fraction high) of the pulse of Osc 2/3 at a shape setting.
double oscPulseDuty(int osc, double shape);
// Largest beat rate |f1 - f2| (Hz) between Osc 1 and Osc 2 from 261 Hz to ~2 kHz, after retuning at 261 Hz.
double oscTrackingBeats(double tolerancePct, unsigned seed);
// Noise: Vpp (0.3 .. 99.7 percentile, as a scope shows it) and band-power difference
// (high 8-16 kHz minus low 100-400 Hz, dB) at a colour setting.
double noiseVpp(double colour);
double noiseTiltDb(double colour);
// Through the matrix: output signal-out Vpp with Osc 1 ramp at full level -> out 1, level 5.
double osc1RampToOutputVpp();
// Octaves of Osc 1 per volt of source EMF through one 2k7 pin (joystick row 15 -> column I).
double osc1CvOctavesPerVolt();

// --- stage 4: filter/oscillator and ring modulator ---
struct FilterOsc { double vpp, hz, thd; };
// Self-oscillation of the filter alone (no input), level full: settled Vpp, frequency, THD.
FilterOsc filterOscillation(double response, double frequency, double tolerancePct = 0.0, unsigned seed = 1);
// Smallest Response (0..10) at which the filter keeps oscillating, at a Frequency setting.
double filterOnsetResponse(double frequency);
// Output Vpp of the filter with no input and Response below the onset (noise of the output).
double filterQuietVpp(double response);
// Gain (output / input amplitude) for a sine of freq Hz and vppIn volts at the input column.
double filterGain(double frequency, double response, double freq, double vppIn = 0.2);
// Octaves of the filter per volt of source EMF through one 2k7 pin (joystick row -> column N).
double filterCvOctavesPerVolt();
// Ring modulator alone: same sine (261 Hz, vppIn) on both inputs -> output Vpp and the ratio
// (dB) of the 2f component to the f component.
struct RingOut { double vpp, twoFoverFdb; };
RingOut ringEqualInputs(double vppIn = 1.5);
// Breakthrough Vpp with vppIn (261 Hz) on one input (0 = A, 1 = B) and nothing on the other.
double ringBreakthroughVpp(int input, double vppIn = 1.5, double tolerancePct = 0.0, unsigned seed = 1);

// --- stage 5: envelope shaper and spring reverb ---
// Envelope alone at 48 kHz, knobs Attack/On/Decay/Off as on the panel (0..10).
// Repetition rate (Hz) of the free-running trapezoid with every knob at 0.
double envFreeRunHz();
// Peak-to-peak of the trapezoid while it free-runs (volts).
double envTrapezoidVpp();
// Seconds the trapezoid stays above half: pressed once with Off 10 (recycled = false), or the
// first cycle of an envelope that starts by itself (recycled = true), On knob at 10.
double envOnSeconds(bool recycled, double tolerancePct = 0.0, unsigned seed = 1);
// Press with Attack 0, On 0; seconds of the decay slope and seconds from its end to the next
// attack (-1 if none within horizonSec). cvColumnVolts: voltage on the Decay column.
struct EnvDecay { double seconds; double recycleAfter; };
EnvDecay envDecay(double decayKnob, double offKnob, double cvColumnVolts = 0.0, double tolerancePct = 0.0,
                  unsigned seed = 1, double horizonSec = 40.0);
// Linear modulator with 1.5 Vpp (at the row) on the input column: output Vpp when the envelope is
// at rest (mV) and the gain output/input when it is held at full.
double envBreakthroughMv(double tolerancePct = 0.0, unsigned seed = 1);
double envPressedGain();
// Spring reverb alone, at the core rate (192 kHz). Gain of a 1 kHz sine, Mix knob given.
double reverbDryGain(double mixKnob);
// Level (dB) of the tail 0.2..0.5 s after a 0.1 s burst of 1 kHz (1 V peak) relative to the input RMS.
double reverbTailDb(double mixKnob, double mixCvRowVolts = 0.0);
// Decay time to -60 dB (2 x the time to -30 dB) of a noise burst at Mix 10 (s).
double reverbDecaySeconds();
// |positive peak + negative peak| / peak-to-peak (%) of a 12 Vpp sine through the reverb at Mix 10.
double reverbClipAsymmetryPct();

std::vector<Row> factoryTable();

}  // namespace monza::measure
