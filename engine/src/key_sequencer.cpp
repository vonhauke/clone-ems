#include "monza/key_sequencer.h"

namespace monza {

void KeySequencer::reset() {
  for (auto& s : mem_) s = Slot{};
  stackCount_ = 0;
  random_ = false;
  randomKey_ = 0;
  lastKey_ = 0;
  mode_ = Mode::Idle;
  waiting_ = false;
  lastTickHeld_ = false;
  lastTickKey_ = -1;
  pos_ = 0;
  acc_ = 0.0;
  dyn_ = 0.0f;
}

uint32_t KeySequencer::next() {
  rng_ ^= rng_ << 13;
  rng_ ^= rng_ >> 17;
  rng_ ^= rng_ << 5;
  return rng_;
}

int KeySequencer::liveKey() const {
  if (random_) return randomKey_;
  return stackCount_ > 0 ? stack_[static_cast<size_t>(stackCount_ - 1)] : -1;
}

void KeySequencer::keyDown(int key, float velocity) {
  if (key < 0 || key >= kKeys) return;
  dyn_ = std::max(dyn_, std::clamp(velocity, 0.0f, 1.0f));
  keyUp(key);                                   // a key goes to the top of the stack once
  stack_[static_cast<size_t>(stackCount_++)] = key;
  lastKey_ = key;
  if (mode_ == Mode::Recording && waiting_) startClock();
}

void KeySequencer::keyUp(int key) {
  int k = 0;
  for (int i = 0; i < stackCount_; ++i)
    if (stack_[static_cast<size_t>(i)] != key) stack_[static_cast<size_t>(k++)] = stack_[static_cast<size_t>(i)];
  stackCount_ = k;
  if (stackCount_ > 0) lastKey_ = stack_[static_cast<size_t>(stackCount_ - 1)];   // the short-term memory follows the key still held
}

void KeySequencer::setRandom(bool held) {
  if (held && !random_) {
    randomKey_ = static_cast<int>(next() % kKeys);
    lastKey_ = randomKey_;
    random_ = true;
    if (mode_ == Mode::Recording && waiting_) startClock();
  } else if (!held) {
    random_ = false;
  }
}

void KeySequencer::pressRecord() {
  for (auto& s : mem_) s = Slot{};
  pos_ = 0;
  acc_ = 0.0;
  lastTickHeld_ = false;
  lastTickKey_ = -1;
  mode_ = Mode::Recording;
  waiting_ = true;                              // the clock waits for the first key
  if (liveKey() >= 0) startClock();
}

void KeySequencer::startClock() {
  waiting_ = false;
  acc_ = 0.0;
  tickRecord();                                 // the first key is stored at once
}

void KeySequencer::pressPlay() {
  waiting_ = false;
  for (int i = 0; i < kSlots; ++i)
    if (mem_[static_cast<size_t>(i)].key >= 0) {
      pos_ = i;
      acc_ = 0.0;
      mode_ = Mode::Playing;
      return;
    }
  mode_ = Mode::Idle;                           // empty memory: nothing to play
}

void KeySequencer::advance(double seconds) {
  dyn_ = static_cast<float>(dyn_ * std::exp(-seconds / kDynamicDecaySeconds));
  if (mode_ == Mode::Idle || waiting_) return;
  acc_ += seconds;
  while (acc_ >= period_) {
    acc_ -= period_;
    if (mode_ == Mode::Recording) tickRecord();
    else tickPlay();
    if (mode_ == Mode::Idle) break;
  }
}

void KeySequencer::tickRecord() {
  if (random_) {
    randomKey_ = static_cast<int>(next() % kKeys);
    lastKey_ = randomKey_;
  }
  const int k = liveKey();
  Slot s;
  if (k >= 0) {
    s.key = static_cast<int8_t>(k);
    s.trig = !(lastTickHeld_ && lastTickKey_ == k);
    lastTickHeld_ = true;
    lastTickKey_ = k;
  } else {
    lastTickHeld_ = false;
    lastTickKey_ = -1;
  }
  mem_[static_cast<size_t>(pos_)] = s;
  pos_ = (pos_ + 1) % kSlots;                   // circular memory: it overwrites after 256 steps
}

void KeySequencer::tickPlay() {
  for (int i = 1; i <= kSlots; ++i) {           // the skip oscillator races over empty slots
    const int p = (pos_ + i) % kSlots;
    if (mem_[static_cast<size_t>(p)].key >= 0) {
      pos_ = p;
      return;
    }
  }
  mode_ = Mode::Idle;
}

double KeySequencer::pitchSemis() const {
  int key = lastKey_;
  if (seqDriving()) key = mem_[static_cast<size_t>(pos_)].key;
  else if (liveKey() >= 0) key = liveKey();
  return static_cast<double>(std::max(0, key) + transpose_);
}

bool KeySequencer::gate() const {
  if (seqDriving()) {
    if (!trig_) return false;
    const Slot& s = mem_[static_cast<size_t>(pos_)];
    if (s.key < 0) return false;
    return !(s.trig && acc_ < kRetriggerFraction * period_);
  }
  return liveKey() >= 0;
}

int KeySequencer::usedSlots() const {
  int n = 0;
  for (const auto& s : mem_) n += s.key >= 0 ? 1 : 0;
  return n;
}

}  // namespace monza
