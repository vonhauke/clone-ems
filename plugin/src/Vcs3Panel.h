#pragma once
// VCS3 panel (stage 8): the front of the instrument drawn in vector, laid out like the reference photos
// (upper panel with the modules, lower panel with the pin matrix, joystick and output channels).
// Nothing here copies any trademark: no manufacturer name or logo, no model name on the panel.
#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"

class Vcs3Content;

class Vcs3Editor : public juce::AudioProcessorEditor, private juce::Timer {
 public:
  explicit Vcs3Editor(MonzaProcessor& p);
  ~Vcs3Editor() override;
  void paint(juce::Graphics& g) override;
  void resized() override;

 private:
  void timerCallback() override;
  std::unique_ptr<Vcs3Content> content_;
};
