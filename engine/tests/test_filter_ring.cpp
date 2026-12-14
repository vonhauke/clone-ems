#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

#include "measure.h"
#include "monza/engine.h"
#include "monza/filter.h"
#include "monza/ring_mod.h"

using namespace monza;
using Catch::Approx;

TEST_CASE("filter: self-oscillation at Response 10, none below 5") {
  const auto o = measure::filterOscillation(10.0, 5.0);
  REQUIRE(o.hz == Approx(261.0).epsilon(0.02));
  REQUIRE(o.vpp == Approx(1.5).epsilon(0.12));
  REQUIRE(measure::filterOscillation(4.5, 5.0).vpp < 0.001);
}

TEST_CASE("filter: lowpass, unity-ish passband at Response 0") {
  // F 8 -> cutoff around 2 kHz: 100 Hz passes, 8 kHz is cut.
  const double pass = measure::filterGain(8.0, 0.0, 100.0);
  const double stop = measure::filterGain(8.0, 0.0, 8000.0);
  REQUIRE(pass > 0.6);
  REQUIRE(pass < 1.5);
  REQUIRE(20.0 * std::log10(stop / pass) < -20.0);
  // One frequency division lower cuts 8 kHz further (at least 12 dB per octave above cutoff).
  const double stop2 = measure::filterGain(7.0, 0.0, 8000.0);
  REQUIRE(20.0 * std::log10(stop2 / stop) < -10.0);
}

TEST_CASE("filter: resonance raises the response near the cutoff") {
  const double f = Filter::dialToHz(6.0);
  REQUIRE(measure::filterGain(6.0, 4.5, f) > 2.0 * measure::filterGain(6.0, 0.0, f));
}

TEST_CASE("filter: CV of 0.2 V (incl. the 2k7 pin) is one octave") {
  Filter a;
  a.prepare(192000.0);
  a.setControls(5.0f, 0.0f, false, 0);
  a.process(0.0f, 0.0f);
  const double f0 = a.lastFrequency();
  a.process(0.0f, static_cast<float>(0.2 * kPinReference));
  REQUIRE(a.lastFrequency() / f0 == Approx(2.0).epsilon(1e-6));
}

TEST_CASE("filter: slew (C31) smooths a CV step; off = immediate") {
  Filter a;
  a.prepare(192000.0);
  a.setControls(5.0f, 0.0f, true, 0);
  a.process(0.0f, 0.0f);
  const float oct = static_cast<float>(0.2 * kPinReference);
  for (int i = 0; i < 192; ++i) a.process(0.0f, oct);  // 1 ms
  const double after1ms = std::log2(a.lastFrequency() / Filter::kRefHz);
  REQUIRE(after1ms > 0.05);
  REQUIRE(after1ms < 0.2);
  a.setControls(5.0f, 0.0f, false, 0);
  a.process(0.0f, oct);
  REQUIRE(std::log2(a.lastFrequency() / Filter::kRefHz) == Approx(1.0).epsilon(1e-6));
}

TEST_CASE("filter: hot input at every setting stays bounded, solver converges") {
  for (float fr : {0.0f, 3.0f, 5.0f, 8.0f, 10.0f}) {
    for (float resp : {0.0f, 5.0f, 10.0f}) {
      Filter a;
      a.prepare(192000.0);
      a.setControls(fr, resp, true, 0);
      int worstIt = 0;
      for (int i = 0; i < 48000; ++i) {
        const float sq = (i / 200) % 2 ? 5.0f : -5.0f;  // 480 Hz, 10 Vpp square
        const float y = a.process(sq, 0.0f);
        REQUIRE(std::isfinite(y));
        REQUIRE(std::abs(y) < 15.0f);
        worstIt = std::max(worstIt, a.lastIterations());
      }
      INFO("F " << fr << " Response " << resp);
      REQUIRE(worstIt <= 8);
    }
  }
}

TEST_CASE("ring modulator: product, double frequency, small breakthrough") {
  const auto r = measure::ringEqualInputs(1.5);
  REQUIRE(r.vpp > 1.5);
  REQUIRE(r.twoFoverFdb > 30.0);
  REQUIRE(measure::ringBreakthroughVpp(0) < 0.010);
  REQUIRE(measure::ringBreakthroughVpp(1) < 0.010);
  RingMod m;
  m.prepare(192000.0);
  for (int i = 0; i < 1000; ++i) REQUIRE(m.process(0.0f, 0.0f) == 0.0f);
}

TEST_CASE("engine: filter row 10 reaches output 1; ring row 13 multiplies Osc 1 by Osc 2") {
  Engine e;
  e.prepare(48000.0);
  EngineParams p;
  p.filterResponse = 10.0f;
  p.filterLevel = 10.0f;
  p.outLevel[0] = 5.0f;
  e.setParams(p);
  e.setPin(9, 0, PinType::White);  // filter -> out 1
  e.reset();
  const int n = 48000;
  std::vector<float> l(n), r(n);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(measure::goertzelAmp(l, n / 2, 261.0, 48000.0) > 0.05);

  Engine e2;
  e2.prepare(48000.0);
  EngineParams q;
  q.waveLevel[0] = 10.0f;  // Osc 1 sine
  q.waveLevel[2] = 10.0f;  // Osc 2 pulse
  q.oscDial[0] = 6.0f;     // 261 Hz
  q.oscDial[1] = 6.0f;
  q.ringLevel = 10.0f;
  q.outLevel[0] = 5.0f;
  e2.setParams(q);
  e2.setPin(2, 4, PinType::White);   // Osc 1 -> ring A
  e2.setPin(3, 5, PinType::White);   // Osc 2 -> ring B
  e2.setPin(12, 0, PinType::White);  // ring -> out 1
  e2.reset();
  e2.process(nullptr, nullptr, l.data(), r.data(), n);
  for (float v : l) REQUIRE(std::isfinite(v));
  REQUIRE(measure::goertzelAmp(l, n / 2, 522.0, 48000.0) > 0.02);
}
