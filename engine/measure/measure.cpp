#include "measure.h"

#include <algorithm>
#include <cmath>

#include "monza/engine.h"
#include "monza/envelope.h"
#include "monza/spring_reverb.h"
#include "monza/filter.h"
#include "monza/input_amp.h"
#include "monza/ring_mod.h"
#include "monza/noise.h"
#include "monza/vco.h"
#include "monza/util.h"

namespace monza::measure {

namespace {
constexpr double kHost = 48000.0;
constexpr double kOsc1RowOhms = 1640.0;  // sine+ramp branches (3k3 / 2k7 + 300 ohm) in parallel

struct Rig {
  Engine e;
  EngineParams p;
  Rig() { e.prepare(kHost); }
  double fs() const { return e.coreRate(); }
  void apply() { e.setParams(p); }
  void run(double seconds, std::vector<float>& l, std::vector<float>& r) {
    const int n = static_cast<int>(seconds * fs());
    l.assign(n, 0.0f); r.assign(n, 0.0f);
    e.processCore(nullptr, nullptr, l.data(), r.data(), n);
  }
};

std::function<float(double)> ramp(double f, double vppAmp) {
  return [f, vppAmp](double t) {
    const double ph = t * f - std::floor(t * f);
    return static_cast<float>(vppAmp * (ph - 0.5));
  };
}
std::function<float(double)> sine(double f, double vppAmp) {
  return [f, vppAmp](double t) { return static_cast<float>(0.5 * vppAmp * std::sin(2.0 * kPi * f * t)); };
}
std::function<float(double)> dc(double v) {
  return [v](double) { return static_cast<float>(v); };
}
}  // namespace

double vpp(const std::vector<float>& x, size_t from) {
  float lo = 1e9f, hi = -1e9f;
  for (size_t i = from; i < x.size(); ++i) { lo = std::min(lo, x[i]); hi = std::max(hi, x[i]); }
  return hi - lo;
}

double goertzelAmp(const std::vector<float>& x, size_t from, double freq, double fs) {
  // Integer number of cycles for a clean estimate.
  const size_t avail = x.size() - from;
  const double cyc = std::floor(avail * freq / fs);
  const size_t n = static_cast<size_t>(cyc * fs / freq);
  double re = 0.0, im = 0.0;
  for (size_t i = 0; i < n; ++i) {
    const double ph = 2.0 * kPi * freq * i / fs;
    re += x[from + i] * std::cos(ph);
    im += x[from + i] * std::sin(ph);
  }
  return 2.0 * std::sqrt(re * re + im * im) / std::max<size_t>(n, 1);
}

double thd(const std::vector<float>& x, size_t from, double f0, double fs, int nHarm) {
  const double a1 = goertzelAmp(x, from, f0, fs);
  double s = 0.0;
  for (int h = 2; h <= nHarm + 1; ++h) {
    if (h * f0 > 0.45 * fs) break;
    const double a = goertzelAmp(x, from, h * f0, fs);
    s += a * a;
  }
  return std::sqrt(s) / std::max(a1, 1e-12);
}

OutPair outputLevelVpp(double level, double tolerancePct, unsigned seed) {
  Rig g;
  g.e.setToleranceSeed(seed);
  g.p.outLevel[0] = g.p.outLevel[1] = static_cast<float>(level);
  g.p.tolerance = static_cast<float>(tolerancePct);
  g.apply();
  g.e.setTestSource(2, ramp(261.0, 1.5), kOsc1RowOhms);  // row 3 = Osc 1 (Thevenin of the sine+ramp pair)
  g.e.setPin(2, 0, PinType::White);                                  // -> column A (out 1)
  g.e.setPin(2, 2, PinType::White);                                  // -> column C (out 2)
  g.e.reset();
  std::vector<float> l, r;
  g.run(0.6, l, r);
  const size_t from = static_cast<size_t>(0.3 * g.fs());
  return {vpp(l, from), vpp(r, from)};
}

double outputTrackingRatio(double level, double tolerancePct, unsigned seed) {
  Rig g;
  g.e.setToleranceSeed(seed);
  g.p.outLevel[0] = g.p.outLevel[1] = static_cast<float>(level);
  g.p.outPan[0] = 0.0f;
  g.p.outPan[1] = 10.0f;
  g.p.tolerance = static_cast<float>(tolerancePct);
  g.apply();
  g.e.setTestSource(2, ramp(261.0, 1.5), Engine::kSourceDriveOhms);
  g.e.setPin(2, 0, PinType::White);
  g.e.setPin(2, 2, PinType::White);
  g.e.reset();
  std::vector<float> l, r;
  g.run(0.6, l, r);
  const size_t from = static_cast<size_t>(0.3 * g.fs());
  return vpp(l, from) / std::max(vpp(r, from), 1e-9);
}

double outputMaxBeforeClipVpp() {
  double best = 0.0;
  for (double amp = 0.5; amp <= 40.0; amp *= 1.06) {
    Rig g;
    g.p.outLevel[0] = g.p.outLevel[1] = 6.0f;
    g.apply();
    g.e.setTestSource(2, sine(261.0, amp), Engine::kSourceDriveOhms);
    g.e.setPin(2, 0, PinType::White);
    g.e.setPin(2, 2, PinType::White);
    g.e.reset();
    std::vector<float> l, r;
    g.run(0.4, l, r);
    const size_t from = static_cast<size_t>(0.2 * g.fs());
    if (thd(l, from, 261.0, g.fs()) > 0.01) break;
    best = vpp(l, from);
  }
  return best;
}

double outputToneDb(double filterKnob, double freq) {
  auto gainAt = [freq](double knob) {
    Rig g;
    g.p.outLevel[0] = 5.0f;
    g.p.outFilter[0] = static_cast<float>(knob);
    g.apply();
    g.e.setTestSource(2, sine(freq, 0.5), Engine::kSourceDriveOhms);
    g.e.setPin(2, 0, PinType::White);
    g.e.reset();
    std::vector<float> l, r;
    g.run(0.5, l, r);
    return goertzelAmp(l, static_cast<size_t>(0.25 * g.fs()), freq, g.fs());
  };
  return gainToDb(gainAt(filterKnob) / gainAt(5.0));
}

double outputCvDbPerVolt() {
  auto levelWithStick = [](float stick) {
    Rig g;
    g.p.outLevel[0] = 3.0f;
    g.p.joyY = stick;          // row 16, +-1.5 V at full deflection
    g.p.joyRangeY = 10.0f;
    g.apply();
    g.e.setTestSource(2, sine(261.0, 1.0), Engine::kSourceDriveOhms);
    g.e.setPin(2, 0, PinType::White);
    g.e.setPin(15, 14, PinType::White);  // stick Y -> column O (out 1 level CV)
    g.e.reset();
    std::vector<float> l, r;
    g.run(0.5, l, r);
    return goertzelAmp(l, static_cast<size_t>(0.25 * g.fs()), 261.0, g.fs());
  };
  // +2/3 deflection = +1 V EMF
  return gainToDb(levelWithStick(2.0f / 3.0f) / levelWithStick(0.0f));
}

double inputAmpVpp(bool mic, double vppIn) {
  InputAmp a;
  const double fs = kHost * 4;
  a.prepare(fs);
  a.setMic(mic);
  std::vector<float> y(static_cast<size_t>(0.3 * fs));
  for (size_t i = 0; i < y.size(); ++i)
    y[i] = a.process(static_cast<float>(0.5 * vppIn * std::sin(2.0 * kPi * 1000.0 * i / fs)));
  return vpp(y, y.size() / 2);
}

double joystickVolts() {
  Rig g;
  g.p.joyX = 1.0f;
  g.p.joyRangeX = 10.0f;
  g.apply();
  g.e.reset();
  std::vector<float> l, r;
  g.run(0.05, l, r);
  return g.e.lastRow(14);
}

double meterControl(double volts) {
  Rig g;
  g.p.meterControl = true;
  g.apply();
  g.e.setTestSource(14, dc(volts), 1.0);
  g.e.setPin(14, 1, PinType::White);  // -> column B (meter)
  g.e.reset();
  std::vector<float> l, r;
  g.run(3.0, l, r);
  return g.e.meterNeedle();
}

double meterSignal(double vppSine) {
  Rig g;
  g.p.meterControl = false;
  g.apply();
  g.e.setTestSource(3, sine(261.0, vppSine), 1.0);
  g.e.setPin(3, 1, PinType::White);
  g.e.reset();
  std::vector<float> l, r;
  g.run(3.0, l, r);
  return g.e.meterNeedle();
}

namespace {
Vco::Kind kindOf(int osc) { return osc == 0 ? Vco::Kind::Osc1 : osc == 1 ? Vco::Kind::Osc2 : Vco::Kind::Osc3; }
constexpr double kCore = 192000.0;

struct VcoRig {
  Vco v;
  Vco::Out last{};
  VcoRig(int osc, double dial, double shape, double tolPct, unsigned seed, int index)
      : v(kindOf(osc)) {
    Tolerance t;
    t.setSeed(seed);
    t.setAmount(static_cast<float>(tolPct / 100.0));
    v.setIndex(index);
    v.prepare(kCore);
    v.setTolerance(t);
    v.setControls(static_cast<float>(dial), static_cast<float>(shape), 0);
  }
};

// Radix-2 FFT power spectrum, Hann window, averaged over segments of n samples.
std::vector<double> psd(const std::vector<float>& x, int n) {
  std::vector<double> acc(n / 2, 0.0);
  const int segs = static_cast<int>(x.size()) / n;
  for (int s = 0; s < segs; ++s) {
    std::vector<double> re(n), im(n, 0.0);
    for (int i = 0; i < n; ++i) re[i] = x[s * n + i] * (0.5 - 0.5 * std::cos(2.0 * kPi * i / n));
    for (int i = 1, j = 0; i < n; ++i) {
      int bit = n >> 1;
      for (; j & bit; bit >>= 1) j ^= bit;
      j ^= bit;
      if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); }
    }
    for (int len = 2; len <= n; len <<= 1) {
      const double ang = -2.0 * kPi / len;
      for (int i = 0; i < n; i += len)
        for (int k = 0; k < len / 2; ++k) {
          const double wr = std::cos(ang * k), wi = std::sin(ang * k);
          const double ur = re[i + k], ui = im[i + k];
          const double vr = re[i + k + len / 2] * wr - im[i + k + len / 2] * wi;
          const double vi = re[i + k + len / 2] * wi + im[i + k + len / 2] * wr;
          re[i + k] = ur + vr; im[i + k] = ui + vi;
          re[i + k + len / 2] = ur - vr; im[i + k + len / 2] = ui - vi;
        }
    }
    for (int i = 0; i < n / 2; ++i) acc[i] += re[i] * re[i] + im[i] * im[i];
  }
  return acc;
}
double bandPower(const std::vector<double>& p, int n, double fs, double lo, double hi) {
  double s = 0.0;
  for (int i = 1; i < n / 2; ++i) {
    const double f = i * fs / n;
    if (f >= lo && f < hi) s += p[i];
  }
  return s;
}
}  // namespace

double oscFrequency(int osc, double dial, double tolPct, unsigned seed, float cv) {
  VcoRig g(osc, dial, 5.0, tolPct, seed, osc);
  g.v.process(cv);
  const double nominal = g.v.lastFrequency();
  if (nominal < 20.0) return nominal;
  const int n = static_cast<int>(std::min(4.0, std::max(0.5, 60.0 / nominal)) * kCore);
  std::vector<float> y(n);
  for (int i = 0; i < n; ++i) y[i] = g.v.process(cv).b;
  const float mid = 0.5f * (*std::min_element(y.begin(), y.end()) + *std::max_element(y.begin(), y.end()));
  double first = -1.0, last = -1.0;
  int count = 0;
  for (int i = 1; i < n; ++i) {
    if (y[i - 1] < mid && y[i] >= mid) {
      const double t = i - 1 + (mid - y[i - 1]) / (y[i] - y[i - 1]);
      if (first < 0) first = t; else ++count;
      last = t;
    }
  }
  return count > 0 ? count * kCore / (last - first) : 0.0;
}

double oscVpp(int osc, int wave, double shape) {
  VcoRig g(osc, osc == 2 ? 8.0 : 5.0, shape, 0.0, 1, osc);
  const int n = static_cast<int>(0.3 * kCore);
  float lo = 1e9f, hi = -1e9f;
  for (int i = 0; i < n; ++i) {
    const auto o = g.v.process(0.0f);
    const float v = wave == 0 ? o.a : o.b;
    lo = std::min(lo, v); hi = std::max(hi, v);
  }
  return hi - lo;
}

double osc1SineThd(double shape) {
  VcoRig g(0, 6.0, shape, 0.0, 1, 0);  // 261 Hz
  std::vector<float> y(static_cast<size_t>(0.5 * kCore));
  for (auto& s : y) s = g.v.process(0.0f).a;
  return thd(y, y.size() / 2, 261.0, kCore, 9);
}

double oscPulseDuty(int osc, double shape) {
  VcoRig g(osc, osc == 2 ? 8.0 : 5.0, shape, 0.0, 1, osc);
  const int n = static_cast<int>(0.4 * kCore);
  int high = 0;
  for (int i = 0; i < n; ++i) if (g.v.process(0.0f).a > 0.0f) ++high;
  return static_cast<double>(high) / n;
}

double oscTrackingBeats(double tolPct, unsigned seed) {
  VcoRig a(0, 6.0, 5.0, tolPct, seed, 0), b(1, 6.0, 5.0, tolPct, seed, 1);
  a.v.process(0.0f); b.v.process(0.0f);
  // Retune Osc 2 with its dial (the vernier) until there are no beats at 261 Hz.
  const double f1 = a.v.lastFrequency();
  double dial = 6.0;
  for (int it = 0; it < 30; ++it) {
    b.v.setControls(static_cast<float>(dial), 5.0f, 0);
    b.v.process(0.0f);
    dial += std::log2(f1 / b.v.lastFrequency()) / 1.5;
  }
  b.v.setControls(static_cast<float>(dial), 5.0f, 0);
  double worst = 0.0;
  for (double oct = 0.0; oct <= 3.0 + 1e-9; oct += 0.25) {
    const float cv = static_cast<float>(oct * 0.32 * kPinReference);
    a.v.process(cv); b.v.process(cv);
    worst = std::max(worst, std::abs(a.v.lastFrequency() - b.v.lastFrequency()));
  }
  return worst;
}

namespace {
std::vector<float> noiseRun(double colour, double seconds) {
  Noise n;
  n.prepare(kCore, 12345);
  n.setColour(static_cast<float>(colour));
  std::vector<float> y(static_cast<size_t>(seconds * kCore));
  for (auto& s : y) s = n.process();
  return y;
}
}  // namespace

double noiseVpp(double colour) {
  auto y = noiseRun(colour, 2.0);
  std::sort(y.begin(), y.end());
  // +-3 sigma (0.15 % / 99.85 %): what the eye reads as the peaks on a scope.
  return y[static_cast<size_t>(0.9985 * (y.size() - 1))] - y[static_cast<size_t>(0.0015 * (y.size() - 1))];
}

double noiseTiltDb(double colour) {
  const int n = 8192;
  auto y = noiseRun(colour, 4.0);
  const auto p = psd(y, n);
  const double lo = bandPower(p, n, kCore, 100.0, 400.0) / 300.0;
  const double hi = bandPower(p, n, kCore, 8000.0, 16000.0) / 8000.0;
  return 10.0 * std::log10(hi / lo);
}

double osc1RampToOutputVpp() {
  Rig g;
  g.p.outLevel[0] = g.p.outLevel[1] = 5.0f;
  g.p.oscDial[0] = 6.0f;
  g.p.waveLevel[1] = 10.0f;  // Osc 1 ramp at full level, sine at 0
  g.apply();
  g.e.setPin(2, 0, PinType::White);  // row 3 (Osc 1) -> column A (out 1)
  g.e.setPin(2, 2, PinType::White);  // and column C (out 2), as in the factory set-up
  g.e.reset();
  std::vector<float> l, r;
  g.run(0.6, l, r);
  return vpp(l, static_cast<size_t>(0.3 * g.fs()));
}

double osc1CvOctavesPerVolt() {
  auto freqAt = [](float emf) {
    Rig g;
    g.p.joyX = emf / 1.5f;     // +-1.5 V full deflection
    g.p.joyRangeX = 10.0f;
    g.apply();
    g.e.setPin(14, 8, PinType::White);  // row 15 (stick X) -> column I (Osc 1 CV)
    g.e.reset();
    std::vector<float> l, r;
    g.run(0.05, l, r);
    return g.e.osc(0).lastFrequency();
  };
  return std::log2(freqAt(0.32f) / freqAt(0.0f)) / 0.32;
}

// --- stage 4 ---
namespace {
struct FilterRig {
  Filter f;
  FilterRig(double frequency, double response, double tolPct = 0.0, unsigned seed = 1) {
    Tolerance t;
    t.setSeed(seed);
    t.setAmount(static_cast<float>(tolPct / 100.0));
    f.setTolerance(t);
    f.prepare(kCore);
    f.setControls(static_cast<float>(frequency), static_cast<float>(response), true, 0);
  }
  // Runs n samples; a short kick on the input for the first 2 ms.
  std::vector<float> run(double seconds, double kickVolts = 0.5) {
    std::vector<float> y(static_cast<size_t>(seconds * kCore));
    const size_t kick = static_cast<size_t>(0.002 * kCore);
    for (size_t i = 0; i < y.size(); ++i) y[i] = f.process(i < kick ? static_cast<float>(kickVolts) : 0.0f, 0.0f);
    return y;
  }
};

double zeroCrossHz(const std::vector<float>& y, size_t from, double fs) {
  double mean = 0.0;
  for (size_t i = from; i < y.size(); ++i) mean += y[i];
  mean /= std::max<size_t>(1, y.size() - from);
  double first = -1.0, last = -1.0;
  int count = 0;
  for (size_t i = from + 1; i < y.size(); ++i) {
    const double a = y[i - 1] - mean, b = y[i] - mean;
    if (a < 0.0 && b >= 0.0) {
      const double t = static_cast<double>(i - 1) + (-a) / (b - a);
      if (first < 0.0) first = t; else ++count;
      last = t;
    }
  }
  return count > 0 ? count * fs / (last - first) : 0.0;
}
}  // namespace

FilterOsc filterOscillation(double response, double frequency, double tolPct, unsigned seed) {
  FilterRig g(frequency, response, tolPct, seed);
  const double f0 = Filter::dialToHz(frequency);
  const double seconds = std::max(0.6, 160.0 / f0);
  const auto y = g.run(seconds);
  const size_t from = static_cast<size_t>(y.size() * 0.75);
  FilterOsc o{};
  o.vpp = vpp(y, from);
  o.hz = zeroCrossHz(y, from, kCore);
  o.thd = o.hz > 0.0 ? thd(y, from, o.hz, kCore, 6) : 1.0;
  return o;
}

double filterOnsetResponse(double frequency) {
  const double f0 = Filter::dialToHz(frequency);
  auto oscillates = [&](double r) {
    FilterRig g(frequency, r);
    const auto y = g.run(std::max(0.5, 300.0 / f0));
    return vpp(y, static_cast<size_t>(y.size() * 0.9)) > 0.02;
  };
  double lo = 3.0, hi = 7.0;
  for (int i = 0; i < 9; ++i) {
    const double m = 0.5 * (lo + hi);
    if (oscillates(m)) hi = m; else lo = m;
  }
  return 0.5 * (lo + hi);
}

double filterQuietVpp(double response) {
  FilterRig g(5.0, response);
  const auto y = g.run(1.0, 0.0);
  return vpp(y, y.size() / 2);
}

double filterGain(double frequency, double response, double freq, double vppIn) {
  FilterRig g(frequency, response);
  const double seconds = std::max(0.5, 40.0 / freq);
  std::vector<float> y(static_cast<size_t>(seconds * kCore));
  for (size_t i = 0; i < y.size(); ++i)
    y[i] = g.f.process(static_cast<float>(0.5 * vppIn * std::sin(2.0 * kPi * freq * i / kCore)), 0.0f);
  return goertzelAmp(y, y.size() / 2, freq, kCore) / (0.5 * vppIn);
}

double filterCvOctavesPerVolt() {
  auto hzAt = [](float emf) {
    Rig g;
    g.p.joyX = emf / 1.5f;
    g.p.joyRangeX = 10.0f;
    g.apply();
    g.e.setPin(14, 13, PinType::White);  // row 15 (stick X) -> column N (filter frequency)
    g.e.reset();
    std::vector<float> l, r;
    g.run(0.15, l, r);  // C31 slew settles in ~9 ms
    return g.e.filter().lastFrequency();
  };
  return std::log2(hzAt(0.2f) / hzAt(0.0f)) / 0.2;
}

RingOut ringEqualInputs(double vppIn) {
  RingMod m;
  m.prepare(kCore);
  std::vector<float> y(static_cast<size_t>(0.5 * kCore));
  for (size_t i = 0; i < y.size(); ++i) {
    const float s = static_cast<float>(0.5 * vppIn * std::sin(2.0 * kPi * 261.0 * i / kCore));
    y[i] = m.process(s, s);
  }
  const size_t from = y.size() / 2;
  const double a2 = goertzelAmp(y, from, 522.0, kCore), a1 = goertzelAmp(y, from, 261.0, kCore);
  return {vpp(y, from), 20.0 * std::log10(std::max(a2, 1e-12) / std::max(a1, 1e-12))};
}

double ringBreakthroughVpp(int input, double vppIn, double tolPct, unsigned seed) {
  RingMod m;
  Tolerance t;
  t.setSeed(seed);
  t.setAmount(static_cast<float>(tolPct / 100.0));
  m.setTolerance(t);
  m.prepare(kCore);
  std::vector<float> y(static_cast<size_t>(0.5 * kCore));
  for (size_t i = 0; i < y.size(); ++i) {
    const float s = static_cast<float>(0.5 * vppIn * std::sin(2.0 * kPi * 261.0 * i / kCore));
    y[i] = input == 0 ? m.process(s, 0.0f) : m.process(0.0f, s);
  }
  return vpp(y, y.size() / 2);
}

// --- stage 5 ---
namespace {
constexpr double kEnvFs = 48000.0;

struct EnvRig {
  Envelope e;
  EnvRig(float a, float on, float dec, float off, unsigned seed = 0, double tolPct = 0.0) {
    if (seed != 0) {
      Tolerance t;
      t.setSeed(seed);
      t.setAmount(static_cast<float>(tolPct / 100.0));
      e.setTolerance(t);
    }
    e.prepare(kEnvFs);
    e.setControls(a, on, dec, off);
  }
  float step(float cv = 0.0f) { return e.process(cv); }
  void press(double seconds) {
    e.setGate(true);
    const int n = static_cast<int>(seconds * kEnvFs);
    for (int i = 0; i < n; ++i) step();
    e.setGate(false);
  }
};

struct Lcg {
  uint32_t s = 12345u;
  float next() { s = s * 1664525u + 1013904223u; return static_cast<float>(s >> 8) / 8388608.0f - 1.0f; }
};

double rmsRange(const std::vector<float>& x, double from, double to, double fs) {
  const size_t a = static_cast<size_t>(from * fs), b = std::min(x.size(), static_cast<size_t>(to * fs));
  double s = 0.0;
  for (size_t i = a; i < b; ++i) s += static_cast<double>(x[i]) * x[i];
  return std::sqrt(s / std::max<size_t>(b - a, 1));
}
}  // namespace

double envFreeRunHz() {
  EnvRig g(0, 0, 0, 0);
  int edges = 0;
  Envelope::Phase prev = g.e.phase();
  const int n = static_cast<int>(2.0 * kEnvFs);
  for (int i = 0; i < n; ++i) {
    g.step();
    if (i > 4800 && g.e.phase() == Envelope::Phase::Attack && prev != Envelope::Phase::Attack) ++edges;
    prev = g.e.phase();
  }
  return edges / (2.0 - 0.1);
}

double envTrapezoidVpp() {
  EnvRig g(0, 0, 0, 0);
  float lo = 1e9f, hi = -1e9f;
  const int n = static_cast<int>(0.5 * kEnvFs);
  for (int i = 0; i < n; ++i) {
    const float v = g.step();
    if (i > 4800) { lo = std::min(lo, v); hi = std::max(hi, v); }
  }
  return hi - lo;
}

double envOnSeconds(bool recycled, double tolPct, unsigned seed) {
  EnvRig g(0, 10, 0, recycled ? 0.0f : 10.0f, seed, tolPct);
  if (!recycled) g.press(0.005);
  long above = 0;
  bool seen = false;
  const long limit = static_cast<long>(30.0 * kEnvFs);
  for (long i = 0; i < limit; ++i) {
    g.step();
    if (g.e.position() > 0.5f) { ++above; seen = true; }
    else if (seen) break;
  }
  return above / kEnvFs;
}

EnvDecay envDecay(double decayKnob, double offKnob, double cv, double tolPct, unsigned seed, double horizonSec) {
  EnvRig g(0, 0, static_cast<float>(decayKnob), static_cast<float>(offKnob), seed, tolPct);
  g.press(0.005);
  const float cvv = static_cast<float>(cv);
  long guard = static_cast<long>(2.0 * kEnvFs);
  while (g.e.phase() != Envelope::Phase::Decay && guard-- > 0) g.step(cvv);
  long d = 0;
  while (g.e.phase() == Envelope::Phase::Decay && d < static_cast<long>(700.0 * kEnvFs)) { g.step(cvv); ++d; }
  long w = 0;
  const long wmax = static_cast<long>(horizonSec * kEnvFs);
  bool rec = false;
  while (w < wmax) {
    g.step(cvv);
    ++w;
    if (g.e.phase() == Envelope::Phase::Attack) { rec = true; break; }
  }
  return {d / kEnvFs, rec ? w / kEnvFs : -1.0};
}

double envBreakthroughMv(double tolPct, unsigned seed) {
  EnvRig g(0, 0, 0, 10, seed, tolPct);   // at rest, no recycling
  g.step();
  const double a = 0.75 * kPinReference;  // 1.5 Vpp at the row, through the 2k7 pin
  float lo = 1e9f, hi = -1e9f;
  for (int i = 0; i < 4800; ++i) {
    const float y = g.e.modulate(static_cast<float>(a * std::sin(2.0 * kPi * 261.0 * i / kEnvFs)));
    lo = std::min(lo, y); hi = std::max(hi, y);
  }
  return (hi - lo) * 1000.0;
}

double envPressedGain() {
  EnvRig g(0, 10, 0, 10);
  g.e.setGate(true);
  for (int i = 0; i < 4800; ++i) g.step();
  const double a = 0.75 * kPinReference;
  float lo = 1e9f, hi = -1e9f;
  for (int i = 0; i < 4800; ++i) {
    const float y = g.e.modulate(static_cast<float>(a * std::sin(2.0 * kPi * 261.0 * i / kEnvFs)));
    lo = std::min(lo, y); hi = std::max(hi, y);
  }
  return (hi - lo) / 1.5;
}

namespace {
std::vector<float> reverbRun(double mixKnob, double cvRow, double burstSec, double totalSec, bool noise, double amp) {
  const double fs = kHost * 4.0;
  SpringReverb r;
  r.prepare(fs);
  r.setMix(static_cast<float>(mixKnob));
  const float cv = static_cast<float>(cvRow * kPinReference);
  const size_t n = static_cast<size_t>(totalSec * fs), nb = static_cast<size_t>(burstSec * fs);
  std::vector<float> y(n);
  Lcg rng;
  for (size_t i = 0; i < n; ++i) {
    float x = 0.0f;
    if (i < nb) x = noise ? static_cast<float>(amp) * rng.next()
                          : static_cast<float>(amp * std::sin(2.0 * kPi * 1000.0 * i / fs));
    y[i] = r.process(x, cv);
  }
  return y;
}
}  // namespace

double reverbDryGain(double mixKnob) {
  const double fs = kHost * 4.0;
  const auto y = reverbRun(mixKnob, 0.0, 0.3, 0.3, false, 0.5);
  return goertzelAmp(y, static_cast<size_t>(0.1 * fs), 1000.0, fs) / 0.5;
}

double reverbTailDb(double mixKnob, double mixCvRowVolts) {
  const double fs = kHost * 4.0;
  const auto y = reverbRun(mixKnob, mixCvRowVolts, 0.1, 0.5, false, 1.0);
  const double input = 1.0 / std::sqrt(2.0);   // RMS of the 1 V burst going in
  const double tail = rmsRange(y, 0.2, 0.5, fs);
  return 20.0 * std::log10(std::max(tail, 1e-9) / input);
}

double reverbDecaySeconds() {
  const double fs = kHost * 4.0;
  const auto y = reverbRun(10.0, 0.0, 0.05, 8.0, true, 1.0);
  const double ref = rmsRange(y, 0.15, 0.2, fs);
  for (double t = 0.25; t < 7.9; t += 0.05) {
    if (rmsRange(y, t, t + 0.05, fs) < ref * std::pow(10.0, -30.0 / 20.0)) return 2.0 * (t - 0.15);
  }
  return 16.0;
}

double reverbClipAsymmetryPct() {
  const double fs = kHost * 4.0;
  const auto y = reverbRun(10.0, 0.0, 0.6, 0.6, false, 6.0);
  float lo = 1e9f, hi = -1e9f;
  for (size_t i = static_cast<size_t>(0.4 * fs); i < y.size(); ++i) { lo = std::min(lo, y[i]); hi = std::max(hi, y[i]); }
  return 100.0 * std::abs(hi + lo) / (hi - lo);
}

std::vector<Row> factoryTable() {
  std::vector<Row> t;
  const char* sm = "EMS SM.pdf, Output Channels";
  const auto l5 = outputLevelVpp(5.0);
  t.push_back({"Saídas", "Nível 5, rampa do Osc 1 nos dois canais (saída esquerda)", "~1 Vpp", sm, l5.left, "Vpp", 0.8, 1.2});
  t.push_back({"Saídas", "Nível 5 (saída direita)", "~1 Vpp", sm, l5.right, "Vpp", 0.8, 1.2});
  const auto l0 = outputLevelVpp(0.0);
  t.push_back({"Saídas", "Vazamento com nível 0", "≤ 5 mVpp", sm, l0.left * 1000.0, "mVpp", 0.0, 5.0});
  for (double lv : {4.0, 5.0, 6.0}) {
    double worst = 1.0;
    for (unsigned s = 1; s <= 20; ++s) {
      const double rr = outputTrackingRatio(lv, 100.0, s);
      if (std::abs(std::log(rr)) > std::abs(std::log(worst))) worst = rr;
    }
    t.push_back({"Saídas", "Diferença entre canais, nível " + std::to_string(static_cast<int>(lv)) +
                 " (pior de 20 unidades, tolerância 100 %)", "dentro de 20 %", sm, (worst - 1.0) * 100.0, "%", -20.0, 20.0});
  }
  t.push_back({"Saídas", "Máximo antes de ceifar (THD < 1 %), nível 6, dois canais", "≥ 2,5 Vpp", sm, outputMaxBeforeClipVpp(), "Vpp", 2.5, 100.0});
  t.push_back({"Saídas", "Filtro de tom em 0, 5 kHz (relativo ao centro)", "corta agudos", "13c5a8.pdf p.11", outputToneDb(0.0, 5000.0), "dB", -40.0, -6.0});
  t.push_back({"Saídas", "Filtro de tom em 10, 100 Hz (relativo ao centro)", "corta graves", "13c5a8.pdf p.11", outputToneDb(10.0, 100.0), "dB", -40.0, -6.0});
  t.push_back({"Saídas", "CV de nível (+1 V no joystick, nível 3)", "15 dB/V (média)", "Handbook p.15", outputCvDbPerVolt(), "dB", 10.0, 20.0});
  t.push_back({"Entradas", "Linha: 2 Vpp na entrada", "4 Vpp", "prompt, parte 3 (ganho ×2,13 do esquema)", inputAmpVpp(false, 2.0), "Vpp", 3.6, 4.6});
  t.push_back({"Entradas", "Microfone: 5 mVpp na entrada", "ganho ≈ 213 (esquema)", "13c5a8.pdf p.21", inputAmpVpp(true, 0.005), "Vpp", 0.95, 1.2});
  t.push_back({"Joystick", "Deflexão total, Range 10", "1,5 V (manual de serviço e Handbook)", "13c5a8.pdf p.7", joystickVolts(), "V", 1.48, 1.52});
  t.push_back({"Medidor", "Modo controle, +1 V na fonte", "fundo de escala (+1)", "Handbook p.15", meterControl(1.0), "", 0.95, 1.05});
  t.push_back({"Medidor", "Modo controle, -0,5 V na fonte", "-0,5 (zero no centro)", "Handbook p.15", meterControl(-0.5), "", -0.55, -0.45});
  t.push_back({"Medidor", "Modo sinal, seno de 4 Vpp", "fundo de escala (1)", "Handbook p.15", meterSignal(4.0), "", 0.9, 1.05});
  // ---- Stage 3 ----
  const char* e1 = "EMS SM.pdf, Oscillator 1 (p.22)";
  const char* e2 = "EMS SM.pdf, Oscillator 2 (p.24)";
  const char* e3 = "EMS SM.pdf, Oscillator 3 (p.26)";
  t.push_back({"Osc 1", "Dial 6", "261 Hz", e1, oscFrequency(0, 6.0), "Hz", 259.0, 263.0});
  t.push_back({"Osc 1", "Dial 8", "2088 Hz (fábrica: ±1 divisão; aqui ±3 %)", e1, oscFrequency(0, 8.0), "Hz", 2025.0, 2150.0});
  t.push_back({"Osc 1", "Seno, Shape 5", "≈ 1,5 Vpp", e1, oscVpp(0, 0), "Vpp", 1.35, 1.65});
  t.push_back({"Osc 1", "Rampa", "≈ 1,5 Vpp", e1, oscVpp(0, 1), "Vpp", 1.35, 1.65});
  t.push_back({"Osc 1", "Seno limpo com Shape em 5 (THD)", "senoidal", e1, osc1SineThd(5.0) * 100.0, "%", 0.0, 1.0});
  t.push_back({"Osc 1", "Shape em 10 distorce o seno (THD)", "Shape altera a forma", e1, osc1SineThd(10.0) * 100.0, "%", 3.0, 100.0});
  t.push_back({"Osc 2", "Dial 6", "261 Hz", e2, oscFrequency(1, 6.0), "Hz", 259.0, 263.0});
  t.push_back({"Osc 2", "Dial 8", "≈ 2088 Hz", e2, oscFrequency(1, 8.0), "Hz", 2025.0, 2150.0});
  t.push_back({"Osc 2", "Dial 10", "≥ 10 kHz", e2, oscFrequency(1, 10.0), "Hz", 10000.0, 1e9});
  t.push_back({"Osc 2", "Pulso", "2 Vpp", e2, oscVpp(1, 0), "Vpp", 1.8, 2.2});
  t.push_back({"Osc 2", "Rampa/triângulo", "3,5 V", e2, oscVpp(1, 1), "Vpp", 3.15, 3.85});
  double worstBeat = 0.0;
  for (unsigned s = 1; s <= 20; ++s) worstBeat = std::max(worstBeat, oscTrackingBeats(100.0, s));
  t.push_back({"Osc 1 × Osc 2", "Rastreio de 261 Hz a ~2 kHz (pior de 20 unidades, tolerância 100 %)", "≤ 3 batimentos/s", e2, worstBeat, "Hz", 0.0, 3.0});
  t.push_back({"Osc 3", "Dial 8", "63 Hz", e3, oscFrequency(2, 8.0), "Hz", 61.0, 65.0});
  t.push_back({"Osc 3", "Dial 10", "500 Hz", e3, oscFrequency(2, 10.0), "Hz", 485.0, 515.0});
  t.push_back({"Osc 3", "Dial 0: período", "> 20 s", e3, 1.0 / oscFrequency(2, 0.0), "s", 20.0, 1e9});
  t.push_back({"Osc 3", "Triângulo, Shape 5", "~5–6 Vpp (6 Vpp no desenho)", e3, oscVpp(2, 1), "Vpp", 5.0, 6.5});
  t.push_back({"Osc 3", "Quadrada, Shape 5", "~5 Vpp", e3, oscVpp(2, 0), "Vpp", 4.5, 5.5});
  t.push_back({"Osc 3", "Quadrada em Shape 5: largura", "50 %", e3, oscPulseDuty(2, 5.0) * 100.0, "%", 48.0, 52.0});
  t.push_back({"Osc 3", "Quadrada em Shape 0: largura (rampa)", "≈ 0 %", e3, oscPulseDuty(2, 0.0) * 100.0, "%", 0.0, 3.0});
  t.push_back({"Osc 3", "Quadrada em Shape 10: largura (rampa)", "≈ 100 %", e3, oscPulseDuty(2, 10.0) * 100.0, "%", 97.0, 100.0});
  t.push_back({"Ruído", "Colour 5, nível máximo", "≈ 3 Vpp", "EMS SM.pdf, Noise (p.28)", noiseVpp(5.0), "Vpp", 2.7, 3.3});
  t.push_back({"Ruído", "Colour 5: inclinação agudo − grave", "branco (plano)", "13c5a8.pdf p.29", noiseTiltDb(5.0), "dB", -1.5, 1.5});
  t.push_back({"Ruído", "Colour 0: inclinação agudo − grave", "grave (vermelho)", "13c5a8.pdf p.29", noiseTiltDb(0.0), "dB", -60.0, -10.0});
  t.push_back({"Ruído", "Colour 10: inclinação agudo − grave", "agudo (azul)", "13c5a8.pdf p.29", noiseTiltDb(10.0), "dB", 10.0, 60.0});
  t.push_back({"Matriz × Osc", "Rampa do Osc 1 em nível máximo → saída 1 (nível 5)", "~1 Vpp", "EMS SM.pdf, Output Channels", osc1RampToOutputVpp(), "Vpp", 0.8, 1.2});
  t.push_back({"Matriz × Osc", "Sensibilidade do Osc 1 por um pino de 2k7", "0,32 V/oit → 3,1 oit/V", "UserManual p.5", osc1CvOctavesPerVolt(), "oit/V", 2.9, 3.2});

  // Stage 4: filter/oscillator and ring modulator.
  const char* sf = "EMS SM.pdf p.16 (Filter/Oscillator)";
  const auto o5 = filterOscillation(10.0, 5.0);
  t.push_back({"Filtro", "Response 10, F 5, nível máximo: oscilação", "≈ 1,5 Vpp", sf, o5.vpp, "Vpp", 1.3, 1.7});
  t.push_back({"Filtro", "Response 10, F 5: frequência", "261 Hz (PR6)", sf, o5.hz, "Hz", 255.0, 267.0});
  t.push_back({"Filtro", "Response 10, F 5: forma (THD)", "razoavelmente senoidal", sf, o5.thd * 100.0, "%", 0.0, 5.0});
  for (double fr : {3.0, 5.0, 8.0})
    t.push_back({"Filtro", "Início da oscilação (Response), F " + std::to_string(static_cast<int>(fr)), "só acima de 5", sf,
                 filterOnsetResponse(fr), "", 4.8, 5.4});
  t.push_back({"Filtro", "Faixa: F 0, Response 10", "~10 Hz (tabela: 5 Hz)", sf, filterOscillation(10.0, 0.0).hz, "Hz", 4.0, 12.0});
  t.push_back({"Filtro", "Faixa: F 10, Response 10", "~12 kHz (tabela: 10 kHz)", sf, filterOscillation(10.0, 10.0).hz, "Hz", 9000.0, 13000.0});
  t.push_back({"Filtro", "Ruído na saída com Response abaixo da oscilação (4)", "< 5 mVpp", sf, filterQuietVpp(4.0) * 1000.0, "mVpp", 0.0, 5.0});
  t.push_back({"Filtro", "Sensibilidade por um pino de 2k7", "0,2 V/oit → 4,9 oit/V", "SOS; Handbook", filterCvOctavesPerVolt(), "oit/V", 4.7, 5.1});
  const char* sr = "EMS SM.pdf p.18 (Ring Modulator)";
  const auto rm = ringEqualInputs(1.5);
  t.push_back({"Anel", "Mesmo seno de 1,5 Vpp nas duas entradas: saída", "≥ a entrada (1,5 Vpp)", sr, rm.vpp, "Vpp", 1.5, 6.0});
  t.push_back({"Anel", "Mesmo seno nas duas entradas: 2f acima de f", "dobro da frequência", sr, rm.twoFoverFdb, "dB", 30.0, 400.0});
  t.push_back({"Anel", "Vazamento, 1,5 Vpp só na entrada A", "≤ 10 mVpp (típico 5)", sr, ringBreakthroughVpp(0) * 1000.0, "mVpp", 2.0, 10.0});
  t.push_back({"Anel", "Vazamento, 1,5 Vpp só na entrada B", "≤ 10 mVpp (típico 5)", sr, ringBreakthroughVpp(1) * 1000.0, "mVpp", 2.0, 10.0});
  double worstLeak = 0.0;
  for (unsigned s = 1; s <= 20; ++s)
    for (int in = 0; in < 2; ++in) worstLeak = std::max(worstLeak, ringBreakthroughVpp(in, 1.5, 100.0, s));
  t.push_back({"Anel", "Vazamento: pior de 20 unidades (tolerância 100 %)", "≤ 10 mVpp", sr, worstLeak * 1000.0, "mVpp", 0.0, 10.0});

  // Stage 5: envelope shaper and spring reverb.
  const char* se = "EMS SM.pdf p.16 (Envelope Shaper)";
  t.push_back({"Envelope", "Todos os botões em 0: repetição do trapézio", "~65 Hz (90 % do máximo; PR12)", se + std::string("; checklist do Cloney"), envFreeRunHz(), "Hz", 58.0, 72.0});
  t.push_back({"Envelope", "Trapézio: excursão", "−3 V (ligado) a +3 V (desligado)", "Handbook; manual do VCS3", envTrapezoidVpp(), "Vpp", 5.8, 6.2});
  t.push_back({"Envelope", "On 10, Attack apertado uma vez: tempo ligado", "≈ 5 s (mínimo absoluto 4 s)", se, envOnSeconds(false), "s", 4.0, 6.0});
  t.push_back({"Envelope", "On 10, reciclando sozinho: tempo ligado", "2,5 s (mínimo da especificação)", se, envOnSeconds(true), "s", 2.4, 3.0});
  const auto d10 = envDecay(10.0, 5.0);
  t.push_back({"Envelope", "Decay 10: duração da descida", "> 15 s", se, d10.seconds, "s", 15.0, 40.0});
  t.push_back({"Envelope", "Decay 10, Off 5: recicla sozinho ao fim (espera até o novo ataque)", "recicla", se, d10.recycleAfter, "s", 0.01, 5.0});
  t.push_back({"Envelope", "Off 7: não recicla (espera 40 s depois da descida)", "não recicla", se, envDecay(0.0, 7.0).recycleAfter, "s (−1 = nunca)", -1.0, -1.0});
  t.push_back({"Envelope", "Off 10: não recicla", "não recicla", se, envDecay(0.0, 10.0).recycleAfter, "s (−1 = nunca)", -1.0, -1.0});
  t.push_back({"Envelope", "Off 0: tempo até o novo ataque", "10 ms (mínimo da especificação)", "Handbook", envDecay(0.0, 0.0).recycleAfter * 1000.0, "ms", 8.0, 12.0});
  t.push_back({"Envelope", "Decay: +0,4 V no CV (incluindo o pino) multiplica o tempo por", "2 (0,4 V/oit)", "SOS; Handbook",
               envDecay(7.0, 10.0, 0.4 * kPinReference, 0.0, 1, 1.0).seconds / envDecay(7.0, 10.0, 0.0, 0.0, 1, 1.0).seconds, "×", 1.9, 2.1});
  t.push_back({"Envelope", "Vazamento do modulador em repouso, 1,5 Vpp na entrada", "≤ 5 mVpp", se, envBreakthroughMv(), "mVpp", 0.0, 5.0});
  t.push_back({"Envelope", "Com Attack apertado: saída ÷ entrada", "≥ 1", se, envPressedGain(), "×", 1.0, 2.5});
  double worstOn = 1e9, worstDecay = 1e9, anyRecycle = -1.0, worstEnvLeak = 0.0;
  for (unsigned s = 1; s <= 20; ++s) {
    worstOn = std::min(worstOn, envOnSeconds(false, 100.0, s));
    worstDecay = std::min(worstDecay, envDecay(10.0, 10.0, 0.0, 100.0, s, 0.1).seconds);
    const double r7 = envDecay(0.0, 7.0, 0.0, 100.0, s, 15.0).recycleAfter;
    if (r7 >= 0.0) anyRecycle = r7;
    worstEnvLeak = std::max(worstEnvLeak, envBreakthroughMv(100.0, s));
  }
  t.push_back({"Envelope", "On 10 pressionado: pior de 20 unidades (tolerância 100 %)", "≥ 4 s", se, worstOn, "s", 4.0, 7.0});
  t.push_back({"Envelope", "Decay 10: pior de 20 unidades (tolerância 100 %)", "> 15 s", se, worstDecay, "s", 15.0, 40.0});
  t.push_back({"Envelope", "Off 7: alguma das 20 unidades recicla? (tolerância 100 %)", "nenhuma", se, anyRecycle, "s (−1 = nenhuma)", -1.0, -1.0});
  t.push_back({"Envelope", "Vazamento: pior de 20 unidades (tolerância 100 %)", "≤ 5 mVpp", se, worstEnvLeak, "mVpp", 0.0, 5.0});

  const char* sv = "EMS SM.pdf p.13 (Reverberation)";
  t.push_back({"Reverb", "Mix 0: ganho de um seno de 1 kHz (seco)", "seco", sv, reverbDryGain(0.0), "×", 0.98, 1.02});
  t.push_back({"Reverb", "Mix 2: cauda 0,2–0,5 s depois de uma rajada", "ainda seco (PR3)", sv, reverbTailDb(2.0), "dB", -400.0, -80.0});
  const double tail10 = reverbTailDb(10.0), tail6 = reverbTailDb(6.0);
  t.push_back({"Reverb", "Mix 10: cauda relativa à rajada", "reverberação audível", sv, tail10, "dB", -40.0, -3.0});
  t.push_back({"Reverb", "Mix 10 menos Mix 6 (crescente a partir de 2)", "+6 dB (mistura linear)", sv, tail10 - tail6, "dB", 5.5, 6.5});
  t.push_back({"Reverb", "Mix 2 com +1,5 V no CV de mix: cauda menos a do Mix 10", "−8,5 dB (−2 V = 0 %, +2 V = 100 %)", "Handbook", reverbTailDb(2.0, 1.5) - tail10, "dB", -9.2, -7.8});
  t.push_back({"Reverb", "Decaimento da cauda (−60 dB)", "até ~2 s", "SOS", reverbDecaySeconds(), "s", 0.6, 3.5});
  t.push_back({"Reverb", "Ceifa com 12 Vpp na entrada: assimetria", "simétrica", sv, reverbClipAsymmetryPct(), "%", 0.0, 10.0});
  return t;
}

}  // namespace monza::measure
