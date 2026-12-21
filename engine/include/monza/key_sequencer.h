#pragma once
// KS: 30-key touch keyboard and 256-step sequencer of the Synthi AKS (service manual 13c5a8.pdf,
// PDF p.35-56), modeled as logic, not as gates.
//  - Keyboard: 30 keys (0 = lowest); the short-term memory holds the last key; transposition pads
//    add +1, +2, +4 and +7 semitones (they act like extra bits of the note DAC, 1 bit = 1 semitone).
//  - Memory: 256 slots, each a note and the trigger bit. RECORD clears the memory and WAITS for the
//    first key; then every clock tick stores the key being held (or an empty slot if none).
//  - PLAY: the clock races over empty slots ("skip") and plays one slot per tick, then loops. So a
//    rest inside the sequence is skipped; notes keep their length. The play head position is the
//    meter reading.
//  - RANDOM pad: while held, every tick picks a random key.
//  - The trigger bit (set on the first tick of each key press) can open the envelope (the Trigger
//    switch); the gate drops for the first part of a triggering step so the envelope attacks again.
#include <algorithm>
#include <cmath>
#include <array>
#include <cstdint>

namespace monza {

class KeySequencer {
 public:
  static constexpr int kKeys = 30;
  static constexpr int kSlots = 256;
  static constexpr double kRetriggerFraction = 0.15;   // of a step (ASSUMPTION)
  static constexpr double kDynamicDecaySeconds = 0.35; // time constant of the dynamic follower (ASSUMPTION)
  enum class Mode { Idle, Recording, Playing };

  KeySequencer() { reset(); }
  void reset();
  void setSeed(uint32_t s) { rng_ = s == 0 ? 1u : s; }

  // Controls (set every control block).
  void setClockSeconds(double s) { period_ = std::max(0.005, s); }
  void setTranspose(int semitones) { transpose_ = std::clamp(semitones, 0, 14); }
  void setSequencerOutput(bool on) { seqOut_ = on; }    // false = Realtime: the output follows the keyboard
  void setTriggerEnabled(bool on) { trig_ = on; }

  // Keyboard and pads.
  void keyDown(int key, float velocity = 0.8f);   // velocity 0..1 charges the dynamic follower
  void keyUp(int key);
  void setRandom(bool held);
  void pressRecord();
  void pressPlay();
  void pressStop() { mode_ = Mode::Idle; waiting_ = false; }

  // Advance the clock (seconds of audio).
  void advance(double seconds);

  // Outputs.
  bool driving() const { return seqDriving() || liveKey() >= 0; }   // the KS controls the pitch row
  double pitchSemis() const;   // key (0..29) + transposition; valid when driving() or after a key press
  bool gate() const;
  // Dynamic function (service manual p.44): the crystal click is held by a diode and capacitor and then
  // decays slowly. Real time only: nothing about the key pressure is recorded. 0..1.
  float dynamic() const { return dyn_; }
  Mode mode() const { return mode_; }
  int position() const { return pos_; }
  bool waiting() const { return waiting_; }
  int usedSlots() const;
  int slotKey(int i) const { return mem_[static_cast<size_t>(i)].key; }
  bool slotTrigger(int i) const { return mem_[static_cast<size_t>(i)].trig; }

 private:
  struct Slot { int8_t key = -1; bool trig = false; };
  bool seqDriving() const { return seqOut_ && mode_ == Mode::Playing; }
  int liveKey() const;
  uint32_t next();
  void startClock();
  void tickRecord();
  void tickPlay();

  std::array<Slot, kSlots> mem_{};
  std::array<int, kKeys> stack_{};
  int stackCount_ = 0;
  bool random_ = false;
  int randomKey_ = 0, lastKey_ = 0;
  Mode mode_ = Mode::Idle;
  bool waiting_ = false, seqOut_ = false, trig_ = true;
  bool lastTickHeld_ = false;
  int lastTickKey_ = -1;
  int pos_ = 0, transpose_ = 0;
  double acc_ = 0.0, period_ = 0.155;
  uint32_t rng_ = 1u;
  float dyn_ = 0.0f;
};

}  // namespace monza
