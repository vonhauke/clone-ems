#include "measure.h"

#include <algorithm>
#include <cmath>

#include "monza/engine.h"
#include "monza/input_amp.h"
#include "monza/util.h"

namespace monza::measure {

namespace {
constexpr double kHost = 48000.0;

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
  g.e.setTestSource(2, ramp(261.0, 1.5), Engine::kSourceDriveOhms);  // row 3 = Osc 1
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
    g.p.joyY = stick;          // row 16, +-2 V at full deflection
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
  // +0.5 deflection = +1 V EMF
  return gainToDb(levelWithStick(0.5f) / levelWithStick(0.0f));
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
  t.push_back({"Joystick", "Deflexão total, Range 10", "2 V (decisão; manuais dizem 1,5 V)", "prompt", joystickVolts(), "V", 1.98, 2.02});
  t.push_back({"Medidor", "Modo controle, +1 V na fonte", "fundo de escala (+1)", "Handbook p.15", meterControl(1.0), "", 0.95, 1.05});
  t.push_back({"Medidor", "Modo controle, -0,5 V na fonte", "-0,5 (zero no centro)", "Handbook p.15", meterControl(-0.5), "", -0.55, -0.45});
  t.push_back({"Medidor", "Modo sinal, seno de 4 Vpp", "fundo de escala (1)", "Handbook p.15", meterSignal(4.0), "", 0.9, 1.05});
  return t;
}

}  // namespace monza::measure
