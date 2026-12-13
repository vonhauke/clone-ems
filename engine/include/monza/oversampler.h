#pragma once
// 4x oversampling with one linear-phase FIR (Kaiser-windowed sinc), polyphase.
// The analog modules run at 4x the host rate; this converts in and out.
#include <vector>

namespace monza {

class Oversampler4 {
 public:
  static constexpr int kFactor = 4;
  static constexpr int kTapsPerPhase = 24;
  static constexpr int kTaps = kFactor * kTapsPerPhase;

  Oversampler4();
  void reset();
  void upsample(float x, float* out4);       // one host sample -> 4 core samples
  float downsample(const float* in4);        // 4 core samples -> one host sample
  // Total latency of up + down, in host samples (rounded).
  static int latencyHostSamples() { return (kTaps - 1 + kFactor / 2) / kFactor; }

 private:
  float h_[kTaps];
  float upHist_[2 * kTapsPerPhase] = {};
  int upPos_ = 0;
  float dnHist_[2 * kTaps] = {};
  int dnPos_ = 0;
};

}  // namespace monza
