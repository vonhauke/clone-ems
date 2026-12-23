#pragma once
// Synthi-style panel (stage 8): the front of the instrument drawn in vector, laid out like the reference photo
// (grey metal panel in a black plastic case, coloured knob caps) with the key cover below: pads, sequencer
// settings and the 30-key keyboard. No manufacturer name or logo, no model name on the panel.
#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"

class AksContent;

class AksEditor : public juce::AudioProcessorEditor, private juce::Timer {
 public:
  explicit AksEditor(MonzaProcessor& p);
  ~AksEditor() override;
  void paint(juce::Graphics& g) override;
  void resized() override;

 private:
  void timerCallback() override;
  std::unique_ptr<AksContent> content_;
};
