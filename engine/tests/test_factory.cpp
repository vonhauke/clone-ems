#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <vector>

#include "measure.h"
#include "monza/engine.h"

using namespace monza;

TEST_CASE("factory targets (stage 2: outputs, inputs, joystick, meter)") {
  for (const auto& row : measure::factoryTable()) {
    INFO(row.block << " | " << row.item << " | target " << row.target << " | measured " << row.value << " " << row.unit);
    CHECK(row.pass());
  }
}

TEST_CASE("feedback through rows 1-2 stays bounded") {
  Engine e;
  e.prepare(48000.0);
  EngineParams p;
  p.outLevel[0] = 10.0f;
  e.setParams(p);
  e.setTestSource(2, [](double t) { return t < 0.001 ? 1.0f : 0.0f; }, 300.0);
  e.setPin(2, 0, PinType::White);
  e.setPin(0, 0, PinType::White);  // channel 1 output back into its own input
  e.reset();
  std::vector<float> l(48000), r(48000);
  e.process(nullptr, nullptr, l.data(), r.data(), 48000);
  for (float v : l) { REQUIRE(std::isfinite(v)); REQUIRE(std::abs(v) < 10.0f); }
}

TEST_CASE("sidechain audio reaches the outputs through input amp 1 -> row 8 -> column A") {
  Engine e;
  e.prepare(48000.0);
  EngineParams p;
  p.inLevel[0] = 10.0f;
  p.outLevel[0] = 5.0f;
  e.setParams(p);
  e.setPin(7, 0, PinType::White);
  e.reset();
  const int n = 24000;
  std::vector<float> in(n), l(n), r(n);
  for (int i = 0; i < n; ++i) in[i] = 0.1f * static_cast<float>(std::sin(2.0 * 3.14159265 * 440.0 * i / 48000.0));
  e.process(in.data(), in.data(), l.data(), r.data(), n);
  const double a = measure::goertzelAmp(l, n / 2, 440.0, 48000.0);
  REQUIRE(a > 0.01);
  REQUIRE(measure::thd(l, n / 2, 440.0, 48000.0) < 0.01);
}

TEST_CASE("silence in, silence out; latency is reported") {
  Engine e;
  e.prepare(44100.0);
  std::vector<float> l(4410), r(4410);
  e.process(nullptr, nullptr, l.data(), r.data(), 4410);
  for (float v : l) REQUIRE(v == 0.0f);
  REQUIRE(Engine::latencySamples() > 0);
  REQUIRE(Engine::latencySamples() < 64);
}
