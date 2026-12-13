#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cmath>

#include "monza/matrix.h"

using namespace monza;
using Catch::Approx;

namespace {
float colFor(PinMatrix& m, const float* e, int c) {
  float vcol[kMatrixSize];
  m.process(e, vcol);
  return vcol[c];
}
}  // namespace

TEST_CASE("single white pin: source 300 ohm -> 2k7 -> 10k") {
  PinMatrix m;
  m.setSourceResistance(0, 300.0);
  m.setPin(0, 5, PinType::White);
  m.solveNow();
  float e[kMatrixSize] = {1.0f};
  REQUIRE(colFor(m, e, 5) == Approx(10000.0 / 13000.0).epsilon(1e-5));
}

TEST_CASE("two sources in one column load each other (not an ideal sum)") {
  PinMatrix m;
  m.setSourceResistance(0, 300.0);
  m.setSourceResistance(1, 300.0);
  m.setPin(0, 3, PinType::White);
  m.setPin(1, 3, PinType::White);
  m.solveNow();
  float e[kMatrixSize] = {1.0f, 0.0f};
  // Hand calculation: vc (1/10k + 2/3k) = 1/3k
  const double expected = (1.0 / 3000.0) / (1.0 / 10000.0 + 2.0 / 3000.0);
  REQUIRE(colFor(m, e, 3) == Approx(expected).epsilon(1e-5));
  REQUIRE(expected < 0.5);  // an ideal summing input would give 0.769
}

TEST_CASE("one source into two columns: the row is loaded") {
  PinMatrix m;
  m.setSourceResistance(4, 1000.0);
  m.setPin(4, 0, PinType::White);
  m.setPin(4, 9, PinType::White);
  m.solveNow();
  float e[kMatrixSize] = {};
  e[4] = 1.0f;
  const double branch = 12700.0, par = branch / 2.0;
  const double vr = par / (par + 1000.0);
  float vcol[kMatrixSize];
  m.process(e, vcol);
  REQUIRE(vcol[0] == Approx(vr * 10000.0 / 12700.0).epsilon(1e-5));
  REQUIRE(vcol[9] == Approx(vcol[0]).epsilon(1e-6));
}

TEST_CASE("green pin attenuates relative to white") {
  PinMatrix w, g;
  w.setPin(0, 0, PinType::White);
  g.setPin(0, 0, PinType::Green);
  w.solveNow();
  g.solveNow();
  REQUIRE(g.solvedGain(0, 0) / w.solvedGain(0, 0) == Approx(0.66).margin(0.01));
}

TEST_CASE("pin tolerance: 0 % is exact, 100 % stays within the pin's class") {
  PinMatrix m;
  Tolerance t;
  t.setSeed(7);
  for (int r = 0; r < kMatrixSize; ++r)
    for (int c = 0; c < kMatrixSize; ++c) m.setPin(r, c, (r + c) % 2 ? PinType::White : PinType::Red);
  m.setTolerance(t);
  REQUIRE(m.pinResistance(3, 4) == Approx(2700.0));
  t.setAmount(1.0f);
  m.setTolerance(t);
  bool anyDiff = false;
  for (int r = 0; r < kMatrixSize; ++r)
    for (int c = 0; c < kMatrixSize; ++c) {
      const double rr = m.pinResistance(r, c);
      const double tol = (r + c) % 2 ? 0.05 : 0.02;
      REQUIRE(std::abs(rr / 2700.0 - 1.0) <= tol + 1e-9);
      if (std::abs(rr - 2700.0) > 1.0) anyDiff = true;
    }
  REQUIRE(anyDiff);
}

TEST_CASE("adding a pin ramps instead of jumping") {
  PinMatrix m;
  m.setPin(0, 0, PinType::White);
  m.solveNow();
  float e[kMatrixSize] = {1.0f};
  m.setPin(1, 0, PinType::White);  // second source (0 V) now loads the column
  m.beginBlock(100);
  float prev = colFor(m, e, 0);
  float maxStep = 0.0f;
  for (int i = 0; i < 120; ++i) {
    const float v = colFor(m, e, 0);
    maxStep = std::max(maxStep, std::abs(v - prev));
    prev = v;
  }
  REQUIRE(maxStep < 0.01f);
  REQUIRE(prev == Approx(m.solvedGain(0, 0)).epsilon(1e-5));
}

TEST_CASE("layouts: Synthi/Mk2 vs Mk1 differ only in rows 1-4 and columns A-C") {
  const auto& a = matrixLayout(LayoutId::Synthi);
  const auto& b = matrixLayout(LayoutId::Mk1);
  for (int r = 4; r < kMatrixSize; ++r) REQUIRE(a.rows[r] == b.rows[r]);
  for (int c = 3; c < kMatrixSize; ++c) REQUIRE(a.cols[c] == b.cols[c]);
  REQUIRE(a.cols[0] == ColDst::Out1);
  REQUIRE(a.cols[1] == ColDst::Meter);
  REQUIRE(b.cols[0] == ColDst::Meter);
  REQUIRE(a.rows[0] == RowSrc::OutCh1);
}
