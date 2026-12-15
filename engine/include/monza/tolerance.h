#pragma once
// Component tolerance: one seed (saved in the plugin state) fixes every deviation, so a
// given "unit" always sounds the same. amount 0 = nominal values; 1 = full tolerance.
#include <algorithm>
#include <cstdint>

namespace monza {

class Tolerance {
 public:
  void setSeed(uint64_t s) { seed_ = s; }
  uint64_t seed() const { return seed_; }
  void setAmount(float a) { amount_ = std::clamp(a, 0.0f, 1.0f); }
  float amount() const { return amount_; }

  // Uniform in [-1, 1], fixed for (seed, key).
  double unit(uint64_t key) const {
    uint64_t z = seed_ ^ (key * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) / static_cast<double>(1ull << 53) * 2.0 - 1.0;
  }
  // nominal * scale(): deviation of at most +-maxFrac at full tolerance.
  double scale(uint64_t key, double maxFrac) const { return 1.0 + amount_ * maxFrac * unit(key); }
  // Additive deviation (e.g. dB): at most +-maxAbs at full tolerance.
  double offset(uint64_t key, double maxAbs) const { return amount_ * maxAbs * unit(key); }

 private:
  uint64_t seed_ = 1;
  float amount_ = 0.0f;
};

// Key spaces, so that deviations never collide between components.
namespace tolkey {
constexpr uint64_t kPin = 0x10000;          // + type*256 + row*16 + col
constexpr uint64_t kOutGain = 0x20000;      // + channel
constexpr uint64_t kOutFloor = 0x20010;     // + channel
constexpr uint64_t kInGain = 0x20020;       // + channel
constexpr uint64_t kOsc = 0x30000;          // + osc*16 + item (see vco.cpp)
constexpr uint64_t kNoise = 0x31000;        // + item
constexpr uint64_t kFilter = 0x32000;       // + item (see filter.cpp)
constexpr uint64_t kRing = 0x33000;         // + item (see ring_mod.cpp)
constexpr uint64_t kEnvelope = 0x34000;     // + item (see envelope.cpp)
constexpr uint64_t kReverb = 0x35000;       // + item (see spring_reverb.cpp)
}  // namespace tolkey

}  // namespace monza
