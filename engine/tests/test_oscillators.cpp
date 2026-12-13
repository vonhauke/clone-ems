#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <vector>

#include "measure.h"
#include "monza/engine.h"
#include "monza/vco.h"

using namespace monza;
using Catch::Approx;

TEST_CASE("dial law: 1.5 octave per division") {
  REQUIRE(Vco::dialToHz(Vco::Kind::Osc1, 6.0) == Approx(261.0));
  REQUIRE(Vco::dialToHz(Vco::Kind::Osc1, 8.0) == Approx(2088.0));
  REQUIRE(Vco::dialToHz(Vco::Kind::Osc3, 8.0) == Approx(63.0));
  REQUIRE(Vco::dialToHz(Vco::Kind::Osc3, 10.0) == Approx(504.0));
}

TEST_CASE("tolerance 0 is exactly nominal, tolerance changes the unit") {
  const double nominal = measure::oscFrequency(1, 6.0, 0.0, 1);
  const double a = measure::oscFrequency(1, 6.0, 100.0, 1);
  const double b = measure::oscFrequency(1, 6.0, 100.0, 2);
  REQUIRE(nominal == Approx(261.0).epsilon(0.002));
  REQUIRE(a != Approx(b).epsilon(1e-6));
  REQUIRE(a == Approx(261.0).epsilon(0.02));
}

TEST_CASE("one octave of CV doubles the frequency") {
  const double f0 = measure::oscFrequency(0, 6.0);
  const double f1 = measure::oscFrequency(0, 6.0, 0.0, 1, static_cast<float>(0.32 * kPinReference));
  REQUIRE(f1 / f0 == Approx(2.0).epsilon(0.002));
  const double g0 = measure::oscFrequency(2, 8.0);
  const double g1 = measure::oscFrequency(2, 8.0, 0.0, 1, static_cast<float>(0.26 * kPinReference));
  REQUIRE(g1 / g0 == Approx(2.0).epsilon(0.002));
}

TEST_CASE("oscillator through the engine: no clicks when the dial moves, output stays finite") {
  Engine e;
  e.prepare(48000.0);
  EngineParams p;
  p.waveLevel[1] = 10.0f;
  p.outLevel[0] = 5.0f;
  e.setParams(p);
  e.setPin(2, 0, PinType::White);
  e.reset();
  std::vector<float> l(48000), r(48000);
  float maxJump = 0.0f, prev = 0.0f;
  for (int blk = 0; blk < 100; ++blk) {
    p.oscDial[0] = 3.0f + 0.04f * blk;  // sweep the dial
    e.setParams(p);
    e.process(nullptr, nullptr, l.data() + blk * 480, r.data() + blk * 480, 480);
  }
  for (int i = 2000; i < 48000; ++i) {
    REQUIRE(std::isfinite(l[i]));
    REQUIRE(std::abs(l[i]) < 5.0f);
    maxJump = std::max(maxJump, std::abs(l[i] - prev));
    prev = l[i];
  }
  // A sawtooth reset is the largest legitimate step (~output swing). Anything larger is a click.
  REQUIRE(maxJump < 1.5f);
}

TEST_CASE("Osc 3 leakage into Osc 2 is off by default and modulates Osc 2 when on") {
  Engine e;
  e.prepare(48000.0);
  EngineParams p;
  p.oscDial[2] = 6.0f;
  e.setParams(p);
  e.reset();
  std::vector<float> l(4800), r(4800);
  e.process(nullptr, nullptr, l.data(), r.data(), 4800);
  const double base = e.osc(1).lastFrequency();
  REQUIRE(base == Approx(Vco::dialToHz(Vco::Kind::Osc2, 5.0)).epsilon(1e-6));
  p.osc3Leak = 1.0f;
  e.setParams(p);
  double lo = 1e9, hi = 0;
  for (int k = 0; k < 40; ++k) {
    e.process(nullptr, nullptr, l.data(), r.data(), 480);
    lo = std::min(lo, e.osc(1).lastFrequency());
    hi = std::max(hi, e.osc(1).lastFrequency());
  }
  REQUIRE(hi / lo > 1.001);
}
