#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <vector>

#include "monza/engine.h"

class MonzaProcessor : public juce::AudioProcessor, private juce::Timer {
 public:
  MonzaProcessor();
  ~MonzaProcessor() override { stopTimer(); }

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout&) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }

  const juce::String getName() const override;
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return 0.0; }

  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}

  void getStateInformation(juce::MemoryBlock&) override;
  void setStateInformation(const void*, int) override;

  // Matrix state (not automatable; saved with the project). Thread-safe.
  monza::PinType getPin(int r, int c) const;
  void setPin(int r, int c, monza::PinType t);
  float meterNeedle() const { return meter_.load(); }
  // KS keyboard (from the editor, any thread) and play-head readout.
  void setKsKey(int key, bool down, float velocity = 0.8f);
  int ksPosition() const { return ksPos_.load(); }
  int ksMode() const { return ksMode_.load(); }

  juce::AudioProcessorValueTreeState apvts;

 private:
  static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
  juce::String matrixToString() const;
  void matrixFromString(const juce::String& s);
  monza::EngineParams readParams() const;
  void handleMidi(const juce::MidiMessage& m);
  // KS pads are momentary: after the audio thread acts on a press, this timer (message thread) puts them back to Off.
  void timerCallback() override;
  std::atomic<uint32_t> padClear_{0};

  monza::Engine engine_;
  std::array<std::atomic<uint8_t>, 256> pins_{};
  std::atomic<uint32_t> pinsVersion_{1};
  uint32_t appliedVersion_ = 0;
  std::atomic<uint64_t> seed_{1};
  std::atomic<float> meter_{0.0f};
  uint64_t appliedSeed_ = 1;
  // MIDI: last-note priority over the notes still held (pitch stays after release, like a keyboard CV).
  std::array<int, 16> held_{};
  int heldCount_ = 0;
  std::atomic<uint32_t> ksKeysMask_{0};
  uint32_t ksKeysApplied_ = 0;
  bool prevRecord_ = false, prevPlay_ = false, prevStop_ = false;
  bool ksMidiOn_ = false;
  bool pendingPlay_ = false, hostPlaying_ = false;
  std::atomic<float> ksKeyVel_{0.8f};
  int ksBaseNote_ = 48;
  std::atomic<int> ksPos_{0}, ksMode_{0};
  std::vector<float> scratch_;
  int scratchBlock_ = 0;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MonzaProcessor)
};
