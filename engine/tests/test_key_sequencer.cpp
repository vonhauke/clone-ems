#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <vector>

#include "monza/engine.h"
#include "monza/key_sequencer.h"

using namespace monza;
using Catch::Approx;

TEST_CASE("ks: the keyboard drives the pitch while a key is held; transposition adds semitones") {
  KeySequencer ks;
  REQUIRE_FALSE(ks.driving());
  ks.keyDown(5);
  REQUIRE(ks.driving());
  REQUIRE(ks.gate());
  REQUIRE(ks.pitchSemis() == Approx(5.0));
  ks.setTranspose(7);
  REQUIRE(ks.pitchSemis() == Approx(12.0));        // tone + fifth pads: +7 semitones
  ks.keyDown(9);
  REQUIRE(ks.pitchSemis() == Approx(16.0));        // last key wins
  ks.keyUp(9);
  REQUIRE(ks.pitchSemis() == Approx(12.0));        // back to the key still held
  ks.keyUp(5);
  REQUIRE_FALSE(ks.driving());
  REQUIRE_FALSE(ks.gate());
  REQUIRE(ks.pitchSemis() == Approx(12.0));        // the short-term memory keeps the last key
}

TEST_CASE("ks: record waits for the first key, notes keep their length, rests are skipped on playback") {
  KeySequencer ks;
  ks.setClockSeconds(0.1);
  ks.setSequencerOutput(true);
  ks.pressRecord();
  ks.advance(0.5);
  REQUIRE(ks.mode() == KeySequencer::Mode::Recording);
  REQUIRE(ks.waiting());
  REQUIRE(ks.position() == 0);                     // the clock has not started
  ks.keyDown(3);                                   // slot 0
  ks.advance(0.25);                                // slots 1 and 2 (same key)
  ks.keyUp(3);
  ks.advance(0.1);                                 // slot 3 stays empty (a rest)
  ks.keyDown(7);
  ks.advance(0.1);                                 // slot 4
  ks.keyUp(7);
  REQUIRE(ks.slotKey(0) == 3);
  REQUIRE(ks.slotTrigger(0));
  REQUIRE(ks.slotKey(1) == 3);
  REQUIRE_FALSE(ks.slotTrigger(1));                // held: no new trigger
  REQUIRE(ks.slotKey(2) == 3);
  REQUIRE(ks.slotKey(3) == -1);
  REQUIRE(ks.slotKey(4) == 7);
  REQUIRE(ks.slotTrigger(4));
  REQUIRE(ks.usedSlots() == 4);

  ks.pressPlay();
  REQUIRE(ks.mode() == KeySequencer::Mode::Playing);
  REQUIRE(ks.position() == 0);
  REQUIRE(ks.pitchSemis() == Approx(3.0));
  ks.advance(0.1);
  REQUIRE(ks.position() == 1);
  ks.advance(0.1);
  REQUIRE(ks.position() == 2);
  ks.advance(0.1);                                 // the rest (slot 3) is skipped
  REQUIRE(ks.position() == 4);
  REQUIRE(ks.pitchSemis() == Approx(7.0));
  ks.advance(0.1);                                 // end of the data: skip to the start and loop
  REQUIRE(ks.position() == 0);
  REQUIRE(ks.pitchSemis() == Approx(3.0));
}

TEST_CASE("ks: the trigger bit drops the gate at the start of a new note; the Trigger switch disables it") {
  KeySequencer ks;
  ks.setClockSeconds(0.1);
  ks.setSequencerOutput(true);
  ks.pressRecord();
  ks.keyDown(2);
  ks.advance(0.15);
  ks.keyUp(2);
  ks.pressPlay();
  REQUIRE_FALSE(ks.gate());                        // first part of a triggering step: the envelope re-attacks
  ks.advance(0.05);
  REQUIRE(ks.gate());
  ks.setTriggerEnabled(false);
  REQUIRE_FALSE(ks.gate());
}

TEST_CASE("ks: Realtime switch ignores the sequence; Random picks keys in range; empty memory does not play") {
  KeySequencer ks;
  ks.setClockSeconds(0.1);
  ks.pressPlay();
  REQUIRE(ks.mode() == KeySequencer::Mode::Idle);
  ks.pressRecord();
  ks.keyDown(4);
  ks.advance(0.2);
  ks.keyUp(4);
  ks.pressPlay();
  ks.setSequencerOutput(false);                    // Realtime
  REQUIRE_FALSE(ks.driving());
  ks.keyDown(10);
  REQUIRE(ks.driving());
  REQUIRE(ks.pitchSemis() == Approx(10.0));
  ks.keyUp(10);
  ks.setSeed(12345);
  ks.setRandom(true);
  bool changed = false;
  int first = static_cast<int>(ks.pitchSemis());
  for (int i = 0; i < 50; ++i) {
    ks.pressRecord();
    ks.advance(0.1);
    const int k = static_cast<int>(ks.pitchSemis());
    REQUIRE(k >= 0);
    REQUIRE(k < KeySequencer::kKeys);
    changed = changed || k != first;
  }
  REQUIRE(changed);
}

TEST_CASE("engine: a KS key is a control voltage on row 16, 1 octave = 12 keys at Pitch Spread 5, and opens the envelope") {
  Engine e;
  e.prepare(48000.0);
  EngineParams p;
  p.ksBaseNote = 60;
  p.ksSpread = 5.0f;
  p.envTrapezoidLevel = 10.0f;
  p.envAttack = 0.0f;                 // quick envelope, so it also closes again within a second
  p.envOn = 0.0f;
  p.envDecay = 0.0f;
  p.envOff = 10.0f;
  e.setParams(p);
  e.setPin(15, 8, PinType::White);    // Stick Y (row 16) -> Osc 1 frequency (column I)
  e.setPin(10, 10, PinType::White);   // trapezoid (row 11) -> Osc 3 frequency (column K)
  e.reset();
  const int n = 48000;
  std::vector<float> l(n), r(n);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(e.lastColumn(10) > 1.5f);   // envelope closed
  e.ksKeyDown(12);                    // base note 60 + 12 keys = one octave up
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(e.lastColumn(8) == Approx(0.32 * kPinReference).epsilon(0.01));
  REQUIRE(e.lastColumn(10) < -1.5f);  // the key opened the envelope
  p.ksSpread = 10.0f;                 // Pitch Spread wider: 1.5 times the interval
  e.setParams(p);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(e.lastColumn(8) == Approx(1.5 * 0.32 * kPinReference).epsilon(0.01));
  e.ksKeyUp(12);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(e.lastColumn(10) > 1.5f);   // closed again
}

TEST_CASE("engine: KS pitch and dynamic reach the Input 1 and Input 2 rows through their level pots") {
  Engine e;
  e.prepare(48000.0);
  EngineParams p;
  p.ksBaseNote = 60;
  p.ksSpread = 5.0f;
  p.ksToInputs = true;
  p.inLevel[0] = 10.0f;
  p.inLevel[1] = 10.0f;
  e.setParams(p);
  e.setPin(7, 8, PinType::White);     // Input 1 (row 8) -> Osc 1 frequency (column I)
  e.setPin(8, 9, PinType::White);     // Input 2 (row 9) -> Osc 2 frequency (column J)
  e.reset();
  const int n = 48000;
  std::vector<float> l(n), r(n);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(std::fabs(e.lastColumn(8)) < 0.01f);
  REQUIRE(std::fabs(e.lastColumn(9)) < 0.01f);
  e.ksKeyDown(12, 1.0f);              // one octave up, full velocity
  e.process(nullptr, nullptr, l.data(), r.data(), 480);
  REQUIRE(e.lastColumn(9) > 0.5f);    // the dynamic follower charged
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(e.lastColumn(8) == Approx(0.32 * kPinReference).epsilon(0.01));
  REQUIRE(e.lastColumn(9) < 0.25f);   // and decays while the key stays down (exp(-1/0.35) = 6% of ~1.5 V)
  p.inLevel[0] = 5.0f;                // the Input level pot scales the pitch
  e.setParams(p);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(e.lastColumn(8) < 0.9 * 0.32 * kPinReference);
  p.ksToInputs = false;
  e.setParams(p);
  e.process(nullptr, nullptr, l.data(), r.data(), n);
  REQUIRE(std::fabs(e.lastColumn(8)) < 0.01f);
}
