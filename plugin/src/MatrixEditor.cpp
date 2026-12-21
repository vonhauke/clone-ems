#include "MatrixEditor.h"

namespace {
juce::Colour pinColour(monza::PinType t) {
  switch (t) {
    case monza::PinType::White: return juce::Colours::white;
    case monza::PinType::Red: return juce::Colour(0xffd23c3c);
    case monza::PinType::Green: return juce::Colour(0xff3cb44b);
    default: return juce::Colours::transparentBlack;
  }
}
const monza::MatrixLayout& currentLayout(MonzaProcessor& p) {
  const int idx = static_cast<int>(p.apvts.getRawParameterValue("matrix_layout")->load());
  return monza::matrixLayout(static_cast<monza::LayoutId>(idx));
}
}  // namespace

juce::Rectangle<float> MatrixGrid::cell(int r, int c) const {
  const float w = (getWidth() - kLabelW) / 16.0f, h = (getHeight() - kLabelH) / 16.0f;
  return {kLabelW + c * w, kLabelH + r * h, w, h};
}

void MatrixGrid::paint(juce::Graphics& g) {
  const auto& lay = currentLayout(proc_);
  g.fillAll(juce::Colour(0xff1d1d1d));
  g.setFont(10.0f);
  for (int c = 0; c < 16; ++c) {
    auto rc = cell(0, c);
    g.setColour(juce::Colours::lightgrey);
    g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + c)),
               juce::Rectangle<float>(rc.getX(), 2.0f, rc.getWidth(), 12.0f), juce::Justification::centred);
    g.saveState();
    g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, rc.getCentreX(), kLabelH - 4.0f));
    g.drawText(lay.colLabels[c], juce::Rectangle<float>(rc.getCentreX(), kLabelH - 10.0f, 40.0f, 12.0f),
               juce::Justification::centredLeft);
    g.restoreState();
  }
  for (int r = 0; r < 16; ++r) {
    auto rc = cell(r, 0);
    g.setColour(juce::Colours::lightgrey);
    g.drawText(juce::String(r + 1) + " " + lay.rowLabels[r], juce::Rectangle<float>(2.0f, rc.getY(), kLabelW - 4.0f, rc.getHeight()),
               juce::Justification::centredLeft);
    for (int c = 0; c < 16; ++c) {
      auto b = cell(r, c).reduced(2.0f);
      g.setColour(juce::Colour(0xff3a3a3a));
      g.fillEllipse(b.withSizeKeepingCentre(5.0f, 5.0f));
      const auto t = proc_.getPin(r, c);
      if (t != monza::PinType::None) {
        g.setColour(pinColour(t));
        g.fillEllipse(b.withSizeKeepingCentre(b.getHeight() * 0.8f, b.getHeight() * 0.8f));
      }
    }
  }
}

void MatrixGrid::mouseDown(const juce::MouseEvent& e) {
  for (int r = 0; r < 16; ++r)
    for (int c = 0; c < 16; ++c)
      if (cell(r, c).contains(e.position)) {
        const auto t = proc_.getPin(r, c);
        proc_.setPin(r, c, t == monza::PinType::None ? currentType : monza::PinType::None);
        repaint();
        return;
      }
}

int KsKeys::keyAt(juce::Point<float> p) const {
  if (p.y < 0.0f || p.y > static_cast<float>(getHeight())) return -1;
  const int k = static_cast<int>(p.x / (static_cast<float>(getWidth()) / 30.0f));
  return k >= 0 && k < 30 ? k : -1;
}

void KsKeys::press(int key, float velocity) {
  if (key == down_) return;
  if (down_ >= 0) proc_.setKsKey(down_, false);
  down_ = key;
  if (down_ >= 0) proc_.setKsKey(down_, true, velocity);
  repaint();
}

void KsBar::paint(juce::Graphics& g) {
  g.setColour(juce::Colour(0xff111111));
  g.fillRect(getLocalBounds());
  const int mode = proc_.ksMode();
  if (mode == 0) return;
  const float w = static_cast<float>(getWidth()) * (static_cast<float>(proc_.ksPosition()) + 1.0f) / 256.0f;
  g.setColour(mode == 1 ? juce::Colour(0xffd04040) : juce::Colour(0xff40c060));
  g.fillRect(0.0f, 0.0f, w, static_cast<float>(getHeight()));
}

void KsKeys::paint(juce::Graphics& g) {
  const int base = static_cast<int>(proc_.apvts.getRawParameterValue("ks_base")->load() + 0.5f);
  const float w = static_cast<float>(getWidth()) / 30.0f;
  for (int k = 0; k < 30; ++k) {
    const int pc = (base + k) % 12;
    const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
    auto r = juce::Rectangle<float>(k * w, 0.0f, w, static_cast<float>(getHeight())).reduced(1.0f);
    g.setColour(k == down_ ? juce::Colour(0xffe8c33c) : (black ? juce::Colour(0xff111111) : juce::Colour(0xffd8d8d8)));
    g.fillRect(r);
    if (pc == 0) { g.setColour(juce::Colours::black); g.setFont(9.0f); g.drawText("C", r.removeFromBottom(12.0f), juce::Justification::centred); }
  }
}

MatrixEditor::MatrixEditor(MonzaProcessor& p) : AudioProcessorEditor(p), proc_(p), grid_(p), keys_(p), bar_(p) {
  addAndMakeVisible(grid_);
  pinType_.addItemList({"White pin (2k7 5%)", "Red pin (2k7 2%)", "Green pin (attenuator)"}, 1);
  pinType_.setSelectedId(1);
  pinType_.onChange = [this] { grid_.currentType = static_cast<monza::PinType>(pinType_.getSelectedId()); };
  addAndMakeVisible(pinType_);
  meter_.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(meter_);
  ksStatus_.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(ksStatus_);
  addAndMakeVisible(keys_);
  addAndMakeVisible(bar_);
  for (auto* param : p.getParameters()) {
    auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param);
    if (ranged == nullptr) continue;
    Ctl c;
    c.label = std::make_unique<juce::Label>("", ranged->getName(40));
    c.slider = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
    c.slider->setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 18);
    c.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, ranged->getParameterID(), *c.slider);
    addAndMakeVisible(*c.label);
    addAndMakeVisible(*c.slider);
    ctls_.push_back(std::move(c));
  }
  setResizable(true, true);
  setResizeLimits(760, 480, 2400, 1500);
  setSize(1000, 700);   // opens smaller than before (was 1300 x 760); the KS keyboard takes the bottom strip
  startTimerHz(20);
}

MatrixEditor::~MatrixEditor() { stopTimer(); }

void MatrixEditor::paint(juce::Graphics& g) { g.fillAll(juce::Colour(0xff2b2b2b)); }

void MatrixEditor::resized() {
  auto area = getLocalBounds().reduced(8);
  auto ksStrip = area.removeFromBottom(44);
  auto statusArea = ksStrip.removeFromLeft(170);
  bar_.setBounds(statusArea.removeFromBottom(8).reduced(2, 0));
  ksStatus_.setBounds(statusArea);
  keys_.setBounds(ksStrip);
  area.removeFromBottom(4);
  // The grid takes about half the width (cells need not be square); the controls get the rest.
  const int gridW = std::clamp(area.getWidth() / 2, 380, area.getHeight() + 40);
  auto left = area.removeFromLeft(gridW);
  auto top = left.removeFromTop(28);
  pinType_.setBounds(top.removeFromLeft(220));
  meter_.setBounds(top.withTrimmedLeft(12));
  grid_.setBounds(left.withTrimmedTop(6));
  area.removeFromLeft(12);
  // Two columns of controls.
  const int perCol = (static_cast<int>(ctls_.size()) + 1) / 2;
  const int rowH = std::max(18, area.getHeight() / std::max(1, perCol));
  const int colW = area.getWidth() / 2;
  int i = 0;
  for (auto& c : ctls_) {
    const int col = i / perCol, row = i % perCol;
    juce::Rectangle<int> r(area.getX() + col * colW, area.getY() + row * rowH, colW - 6, rowH);
    c.label->setBounds(r.removeFromLeft(105));
    c.slider->setBounds(r);
    ++i;
  }
}

void MatrixEditor::timerCallback() {
  const bool control = proc_.apvts.getRawParameterValue("meter_control")->load() > 0.5f;
  meter_.setText(juce::String("Meter (") + (control ? "control" : "signal") + "): " +
                     juce::String(proc_.meterNeedle(), 2),
                 juce::dontSendNotification);
  const int mode = proc_.ksMode();
  ksStatus_.setText(juce::String("KS: ") + (mode == 1 ? "recording" : mode == 2 ? "playing" : "idle") +
                        "  step " + juce::String(proc_.ksPosition()),
                    juce::dontSendNotification);
  bar_.repaint();
  grid_.repaint();
}
