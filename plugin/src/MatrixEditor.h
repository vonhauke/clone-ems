#pragma once
// TEMPORARY editor for stage 2 (the real panels arrive in stage 8):
// a clickable 16 x 16 pin grid plus a slider for every parameter and a meter readout.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

#include "PluginProcessor.h"

class MatrixGrid : public juce::Component {
 public:
  explicit MatrixGrid(MonzaProcessor& p) : proc_(p) {}
  void paint(juce::Graphics& g) override;
  void mouseDown(const juce::MouseEvent& e) override;
  monza::PinType currentType = monza::PinType::White;

 private:
  juce::Rectangle<float> cell(int r, int c) const;
  MonzaProcessor& proc_;
  static constexpr int kLabelW = 64, kLabelH = 56;
};

class MatrixEditor : public juce::AudioProcessorEditor, private juce::Timer {
 public:
  explicit MatrixEditor(MonzaProcessor& p);
  ~MatrixEditor() override;
  void paint(juce::Graphics& g) override;
  void resized() override;

 private:
  void timerCallback() override;
  MonzaProcessor& proc_;
  MatrixGrid grid_;
  juce::ComboBox pinType_;
  juce::Label meter_;
  struct Ctl {
    std::unique_ptr<juce::Label> label;
    std::unique_ptr<juce::Slider> slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
  };
  std::vector<Ctl> ctls_;
};
