#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

#include "measure.h"
#include "monza/engine.h"
#include "monza/envelope.h"
#include "monza/spring_reverb.h"

using namespace monza;
using Catch::Approx;

TEST_CASE("envelope: free-running trapezoid at ~65 Hz, between -3 V and +3 V") {
  REQUIRE(measure::envFreeRunHz() == Approx(65.0).margin(7.0));
  REQUIRE(measure::envTrapezoidVpp() == Approx(6.0).margin(0.2));
}

TEST_CASE("envelope: On time pressed once ~5 s, recycling 2.5 s") {
  REQUIRE(measure::envOnSeconds(false) == Approx(5.0).margin(0.8));
  REQUIRE(measure::envOnSeconds(true) == Approx(2.5).margin(0.4));
}

TEST_CASE("envelope: Decay 10 exceeds 15 s and recycles; Off 7 and 10 do not recycle") {
  const auto d = measure::envDecay(10.0, 5.0);
  REQUIRE(d.seconds > 15.0);
  REQUIRE(d.recycleAfter > 0.0);
  REQUIRE(d.recycleAfter < 5.0);
  REQUIRE(measure::envDecay(0.0, 7.0, 0.0, 0.0, 1, 15.0).recycleAfter < 0.0);
  REQUIRE(measure::envDecay(0.0, 10.0, 0.0, 0.0, 1, 15.0).recycleAfter < 0.0);
}

TEST_CASE("envelope: Decay CV of 0.4 V (including the 2k7 pin) doubles the decay time") {
  const double a = measure::envDecay(6.0, 10.0, 0.0, 0.0, 1, 0.5).seconds;
  const double b = measure::envDecay(6.0, 10.0, 0.4 * kPinReference, 0.0, 1, 0.5).seconds;
  REQUIRE(b / a == Approx(2.0).epsilon(0.03));
}

TEST_CASE("envelope: pressing during the decay continues the attack from the present voltage") {
  Envelope e;
  e.prepare(48000.0);
  e.setControls(5.0f, 0.0f, 8.0f, 10.0f);  // attack ~0.07 s, decay 9.5 s
  e.setGate(true);
  for (int i = 0; i < 48000; ++i) e.process(0.0f);   // reaches full and holds
  REQUIRE(e.position() == Approx(1.0f));
  REQUIRE(e.phase() == Envelope::Phase::On);
  e.setGate(false);
  for (int i = 0; i < 48000 * 3; ++i) e.process(0.0f);  // 3 s of decay
  const float before = e.position();
  REQUIRE(before < 0.9f);
  REQUIRE(before > 0.1f);
  e.setGate(true);
  e.process(0.0f);
  REQUIRE(e.phase() == Envelope::Phase::Attack);
  REQUIRE(e.position() > before - 0.01f);            // not restarted from zero
  for (int i = 0; i < 48000; ++i) e.process(0.0f);
  REQUIRE(e.position() == Approx(1.0f));             // held while pressed
}

TEST_CASE("envelope: modulator leaks little at rest and does not lose level when open") {
  REQUIRE(measure::envBreakthroughMv() < 5.0);
  REQUIRE(measure::envPressedGain() >= 1.0);
  Envelope e;
  e.prepare(48000.0);
  REQUIRE(e.modulate(0.0f) == 0.0f);
  for (float in : {-5.0f, -1.0f, 1.0f, 5.0f}) REQUIRE(std::isfinite(e.modulate(in)));
}

TEST_CASE("reverb: dry at Mix 0 and 2, tail grows from 2, decays in about 2 s") {
  REQUIRE(measure::reverbDryGain(0.0) == Approx(1.0).epsilon(0.02));
  REQUIRE(measure::reverbTailDb(2.0) < -80.0);
  const double t10 = measure::reverbTailDb(10.0), t6 = measure::reverbTailDb(6.0);
  REQUIRE(t10 > -40.0);
  REQUIRE(t10 - t6 == Approx(6.0).margin(0.5));
  const double rt = measure::reverbDecaySeconds();
  REQUIRE(rt > 0.6);
  REQUIRE(rt < 3.5);
}

TEST_CASE("reverb: Mix CV, clips symmetrically, stays bounded") {
  const double full = measure::reverbTailDb(10.0);
  REQUIRE(measure::reverbTailDb(2.0, 1.5) - full == Approx(-8.5).margin(0.7));
  REQUIRE(measure::reverbClipAsymmetryPct() < 10.0);
  SpringReverb r;
  r.prepare(192000.0);
  r.setMix(10.0f);
  unsigned s = 1;
  for (int i = 0; i < 192000 * 3; ++i) {
    s = s * 1664525u + 1013904223u;
    const float x = 10.0f * (static_cast<float>(s >> 8) / 8388608.0f - 1.0f);
    const float y = r.process(x, 0.0f);
    REQUIRE(std::isfinite(y));
    REQUIRE(std::abs(y) < 6.0f);
  }
}

TEST_CASE("engine: trapezoid row 11 drives a CV column; envelope row 12 passes a signal only when pressed") {
  Engine e;
  e.prepare(48000.0);
  EngineParams p;
  p.envTrapezoidLevel = 10.0f;
  p.envSignalLevel = 10.0f;
  p.envOff = 10.0f;
  p.outLevel[0] = 5.0f;
  e.setParams(p);
  e.setPin(10, 10, PinType::White);   // trapezoid (row 11) -> Osc 3 frequency (column K)
  e.setPin(3, 3, PinType::White);     // Osc 2 (row 4) -> envelope input (column D)
  e.setPin(11, 0, PinType::White);    // envelope signal (row 12) -> out 1
  e.setTestSource(3, [](double t) { return static_cast<float>(0.75 * std::sin(2.0 * kPi * 261.0 * t)); }, 1640.0);
  e.reset();
  const int n = 48000;
  std::vector<float> l(n), r(n);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(e.lastColumn(10) > 1.5f);                                   // +3 V at rest
  REQUIRE(measure::goertzelAmp(l, n / 2, 261.0, 48000.0) < 0.005);    // closed
  p.envTrigger = true;
  e.setParams(p);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(e.lastColumn(10) < -1.5f);                                  // -3 V when on
  REQUIRE(measure::goertzelAmp(l, n / 2, 261.0, 48000.0) > 0.05);     // open
}

TEST_CASE("engine: reverb row 14 carries the dry signal at Mix 0") {
  Engine e;
  e.prepare(48000.0);
  EngineParams p;
  p.reverbLevel = 10.0f;
  p.outLevel[0] = 5.0f;
  e.setParams(p);
  e.setPin(3, 6, PinType::White);     // Osc 2 (row 4) -> reverb input (column G)
  e.setPin(13, 0, PinType::White);    // reverb (row 14) -> out 1
  e.setTestSource(3, [](double t) { return static_cast<float>(0.75 * std::sin(2.0 * kPi * 261.0 * t)); }, 1640.0);
  e.reset();
  const int n = 48000;
  std::vector<float> l(n), r(n);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(measure::goertzelAmp(l, n / 2, 261.0, 48000.0) > 0.05);
  for (float v : l) REQUIRE(std::isfinite(v));
}

TEST_CASE("engine: MIDI note is a control voltage on row 16, middle C = 0 V, 1 oct per octave at Osc 1") {
  // Column voltage for one octave of Osc 1: sensitivity * kPinReference (octaves = colV / (sens * kPinReference)).
  const double oneOct = 0.32 * kPinReference;
  for (float range : {0.0f, 5.0f, 10.0f}) {          // the joystick range changes the source resistance of row 16
    Engine e;
    e.prepare(48000.0);
    EngineParams p;
    p.joyRangeY = range;
    e.setParams(p);
    e.setPin(15, 8, PinType::White);    // Stick Y (row 16) -> Osc 1 frequency (column I)
    e.reset();
    const int n = 4800;
    std::vector<float> l(n), r(n);
    e.setMidiNote(60);
    e.process(nullptr, nullptr, l.data(), r.data(), n);
    REQUIRE(e.lastColumn(8) == Approx(0.0f).margin(0.005f));
    e.setMidiNote(72);                  // one octave up
    e.process(nullptr, nullptr, l.data(), r.data(), n);
    REQUIRE(e.lastColumn(8) == Approx(oneOct).epsilon(0.01));
    e.setMidiNote(48);                  // one octave down
    e.process(nullptr, nullptr, l.data(), r.data(), n);
    REQUIRE(e.lastColumn(8) == Approx(-oneOct).epsilon(0.01));
    e.setMidiNote(67);                  // a fifth up: 7 semitones
    e.process(nullptr, nullptr, l.data(), r.data(), n);
    REQUIRE(e.lastColumn(8) == Approx(oneOct * 7.0 / 12.0).epsilon(0.01));
  }
}

TEST_CASE("engine: external gate (MIDI note on) opens the envelope like the button") {
  Engine e;
  e.prepare(48000.0);
  EngineParams p;
  p.envTrapezoidLevel = 10.0f;
  p.envOff = 10.0f;
  e.setParams(p);
  e.setPin(10, 10, PinType::White);   // trapezoid (row 11) -> Osc 3 frequency (column K)
  e.reset();
  const int n = 48000;
  std::vector<float> l(n), r(n);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(e.lastColumn(10) > 1.5f);   // +3 V at rest
  e.setExternalGate(true);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(e.lastColumn(10) < -1.5f);  // -3 V when on
}
