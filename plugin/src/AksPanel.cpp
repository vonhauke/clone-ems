#include "AksPanel.h"

#include <cmath>
#include <functional>
#include <vector>

#include "MatrixEditor.h"   // MatrixGrid, KsKeys, KsBar (the same pieces the provisional editor uses)

namespace {
constexpr int kW = 1200, kH = 1440;           // design size (keyboard shown); the editor scales it
constexpr int kHClosed = 1235;                // design height with the keyboard folded away
// Positions below are in the coordinates of the reference photo; the panel starts at (175, 100).
juce::Point<int> P(int x, int y) { return {x - 125, y - 60}; }
juce::Rectangle<int> R(int x, int y, int w, int h) { return {x - 125, y - 60, w, h}; }

const juce::Colour kInk(0xff1b1b1b), kGrey(0xff555555);

juce::Font font(float h, bool bold = false) {
  return juce::Font(juce::FontOptions().withHeight(h).withStyle(bold ? "Bold" : "Regular"));
}


// Round knob drawn like the originals: black skirt, light pointer, 0..10 scale around it.
class PanelLnF : public juce::LookAndFeel_V4 {
 public:
  void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1,
                        juce::Slider& s) override {
    const float r = static_cast<float>(static_cast<double>(s.getProperties()["r"]));
    const bool dial = static_cast<bool>(s.getProperties()["dial"]);
    const juce::Colour cap(static_cast<juce::uint32>(static_cast<int>(s.getProperties().getWithDefault("cap", juce::var(static_cast<int>(0xff1c1c1c))))));
    const auto c = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h)).getCentre();
    const juce::Colour ink(static_cast<juce::uint32>(static_cast<int>(s.getProperties().getWithDefault("ink", juce::var(static_cast<int>(kInk.getARGB())))))); 
    g.setFont(font(juce::jmax(10.0f, r * 0.42f)));
    for (int i = 0; i <= 10; ++i) {
      const float a = a0 + (a1 - a0) * static_cast<float>(i) / 10.0f;
      const float sn = std::sin(a), cs = -std::cos(a);
      g.setColour(ink);
      g.drawLine(c.x + sn * (r + 3.0f), c.y + cs * (r + 3.0f), c.x + sn * (r + 8.0f), c.y + cs * (r + 8.0f), 1.5f);
      g.drawText(juce::String(i), juce::Rectangle<float>(18.0f, 14.0f).withCentre({c.x + sn * (r + 17.0f), c.y + cs * (r + 17.0f)}),
                 juce::Justification::centred);
    }
    if (dial) {                                    // frequency dials: a silver bezel under the knob
      g.setColour(juce::Colour(0xffb8b8b8));
      g.fillEllipse(juce::Rectangle<float>(2.0f * (r + 6.0f), 2.0f * (r + 6.0f)).withCentre(c));
      g.setColour(juce::Colour(0xff8a8a8a));
      g.drawEllipse(juce::Rectangle<float>(2.0f * (r + 6.0f), 2.0f * (r + 6.0f)).withCentre(c), 1.5f);
    }
    auto kb = juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(c);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3a3a3a), kb.getX(), kb.getY(), juce::Colour(0xff060606), kb.getRight(), kb.getBottom(), false));
    g.fillEllipse(kb);
    g.setColour(juce::Colour(0xff777777));
    g.drawEllipse(kb.reduced(1.0f), 1.0f);
    g.setColour(cap);
    g.fillEllipse(kb.reduced(r * 0.28f));
    const float a = a0 + pos * (a1 - a0);
    g.setColour(cap.getBrightness() > 0.6f ? juce::Colours::black : juce::Colours::white);
    g.drawLine(c.x + std::sin(a) * r * 0.25f, c.y - std::cos(a) * r * 0.25f, c.x + std::sin(a) * r * 0.92f, c.y - std::cos(a) * r * 0.92f, 3.0f);
  }
};

class Knob : public juce::Slider {
 public:
  Knob(float radius, bool dial) : juce::Slider(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox), r_(radius) {
    getProperties().set("r", static_cast<double>(radius));
    getProperties().set("dial", dial);
    setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    setPopupDisplayEnabled(true, true, nullptr);
    setDoubleClickReturnValue(true, 5.0);
  }
  bool hitTest(int x, int y) override {
    const float dx = static_cast<float>(x) - getWidth() * 0.5f, dy = static_cast<float>(y) - getHeight() * 0.5f;
    return dx * dx + dy * dy <= (r_ + 6.0f) * (r_ + 6.0f);
  }
  float radius() const { return r_; }

 private:
  float r_;
};

// Small toggle lever (meter switch, mic switches).
class Lever : public juce::ToggleButton {
 public:
  void paintButton(juce::Graphics& g, bool, bool) override {
    auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff222222));
    g.fillRoundedRectangle(b.withSizeKeepingCentre(14.0f, b.getHeight() * 0.5f), 3.0f);
    const bool up = getToggleState();
    g.setColour(juce::Colour(0xffc83a2a));
    const float cy = b.getCentreY(), tip = up ? cy - b.getHeight() * 0.32f : cy + b.getHeight() * 0.32f;
    g.drawLine(b.getCentreX(), cy, b.getCentreX(), tip, 5.0f);
    g.fillEllipse(juce::Rectangle<float>(9.0f, 9.0f).withCentre({b.getCentreX(), tip}));
  }
};

// Red push pad (the "attack" button): click to latch on or off.
class Pad : public juce::ToggleButton {
 public:
  void paintButton(juce::Graphics& g, bool, bool) override {
    auto b = getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(juce::Colour(0xffbbbbbb));
    g.fillEllipse(b);
    g.setColour(getToggleState() ? juce::Colour(0xffff4a3a) : juce::Colour(0xff9a1c14));
    g.fillEllipse(b.reduced(5.0f));
    g.setColour(juce::Colour(0x66ffffff));
    g.fillEllipse(b.reduced(5.0f).withTrimmedBottom(b.getHeight() * 0.5f).reduced(5.0f));
  }
};

// Joystick: drag inside the well. It keeps its position, like the friction-held stick.
class Stick : public juce::Component {
 public:
  explicit Stick(MonzaProcessor& p) : proc_(p) {}
  void paint(juce::Graphics& g) override {
    auto b = getLocalBounds().toFloat().reduced(3.0f);
    const auto c = b.getCentre();
    const float rad = b.getWidth() * 0.5f;
    g.setColour(juce::Colour(0xff9c9c9c));
    g.fillEllipse(b.expanded(3.0f));
    g.setColour(juce::Colour(0xff0d0d0d));
    g.fillEllipse(b);
    g.setColour(juce::Colour(0xff2a2a2a));
    g.drawEllipse(b.reduced(rad * 0.45f), 1.0f);
    const float x = proc_.apvts.getRawParameterValue("joy_x")->load(), y = proc_.apvts.getRawParameterValue("joy_y")->load();
    const juce::Point<float> tip(c.x + x * rad * 0.68f, c.y - y * rad * 0.68f);
    g.setColour(juce::Colour(0xffb5b5b5));
    g.drawLine(c.x, c.y, tip.x, tip.y, 7.0f);
    g.setColour(juce::Colour(0xffe2e2e2));
    g.fillEllipse(juce::Rectangle<float>(20.0f, 20.0f).withCentre(tip));
    g.setColour(juce::Colour(0xff666666));
    g.drawEllipse(juce::Rectangle<float>(20.0f, 20.0f).withCentre(tip), 1.2f);
  }
  void mouseDown(const juce::MouseEvent& e) override {
    if (auto* p = proc_.apvts.getParameter("joy_x")) p->beginChangeGesture();
    if (auto* p = proc_.apvts.getParameter("joy_y")) p->beginChangeGesture();
    set(e.position);
  }
  void mouseDrag(const juce::MouseEvent& e) override { set(e.position); }
  void mouseUp(const juce::MouseEvent&) override {
    if (auto* p = proc_.apvts.getParameter("joy_x")) p->endChangeGesture();
    if (auto* p = proc_.apvts.getParameter("joy_y")) p->endChangeGesture();
  }
  void mouseDoubleClick(const juce::MouseEvent&) override { put("joy_x", 0.0f); put("joy_y", 0.0f); repaint(); }

 private:
  void put(const char* id, float v) {
    if (auto* p = proc_.apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v));
  }
  void set(juce::Point<float> pos) {
    const auto b = getLocalBounds().toFloat().reduced(3.0f);
    const float rad = b.getWidth() * 0.5f * 0.68f;
    put("joy_x", juce::jlimit(-1.0f, 1.0f, (pos.x - b.getCentreX()) / rad));
    put("joy_y", juce::jlimit(-1.0f, 1.0f, -(pos.y - b.getCentreY()) / rad));
    repaint();
  }
  MonzaProcessor& proc_;
};

// Moving-coil meter (needle from the engine: -1..1 in control mode, 0..1 in signal mode).
class MeterView : public juce::Component {
 public:
  explicit MeterView(MonzaProcessor& p) : proc_(p) {}
  void paint(juce::Graphics& g) override {
    auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff2a2a2a));
    g.fillRoundedRectangle(b, 6.0f);
    auto face = b.reduced(7.0f);
    g.setColour(juce::Colour(0xfff1efe6));
    g.fillRoundedRectangle(face, 3.0f);
    const bool control = proc_.apvts.getRawParameterValue("meter_control")->load() > 0.5f;
    const float v = juce::jlimit(-1.1f, 1.1f, proc_.meterNeedle());
    const juce::Point<float> pivot(face.getCentreX(), face.getBottom() + face.getHeight() * 0.25f);
    const float len = face.getHeight() * 1.05f;
    const float span = juce::degreesToRadians(52.0f);
    g.setColour(kInk);
    g.setFont(font(11.0f));
    for (int i = 0; i <= 10; ++i) {
      const float a = (control ? -span + 2.0f * span * static_cast<float>(i) / 10.0f : -span + 2.0f * span * static_cast<float>(i) / 10.0f);
      g.drawLine(pivot.x + std::sin(a) * len * 0.86f, pivot.y - std::cos(a) * len * 0.86f, pivot.x + std::sin(a) * len * 0.93f, pivot.y - std::cos(a) * len * 0.93f, i % 5 == 0 ? 2.0f : 1.0f);
    }
    g.drawText(control ? "-1   0   +1" : "0      signal", face.withTrimmedTop(face.getHeight() * 0.5f).withHeight(14.0f), juce::Justification::centred);
    const float pos = control ? v : (v * 2.0f - 1.0f);
    const float a = juce::jlimit(-span * 1.08f, span * 1.08f, pos * span);
    g.setColour(juce::Colour(0xffb02a1e));
    g.drawLine(pivot.x, pivot.y, pivot.x + std::sin(a) * len * 0.9f, pivot.y - std::cos(a) * len * 0.9f, 2.0f);
  }

 private:
  MonzaProcessor& proc_;
};

const juce::Colour kPanelGrey(0xffd8d8d3), kPanelEdge(0xff8f8f8a), kLidBlack(0xff1a1a1a), kPadBlue(0xff2a93e3), kPadBlueLit(0xff8fd0ff),
    kLidText(0xffcfcfcf);
constexpr juce::uint32 kCapGreen = 0xff3db54a, kCapBlue = 0xff1f86e0, kCapYellow = 0xfff1d11d, kCapRed = 0xffc4202b, kCapWhite = 0xfff2f2ee;

juce::Rectangle<int> D(int x, int y, int w, int h) { return {x, y, w, h}; }   // plain design coordinates (lid area)

// Blue pad of the key cover: either latches (transposition, Play/Record/Stop, which the processor clears) or acts while held (Random).
class PadButton : public juce::Button {
 public:
  PadButton(const juce::String& text, MonzaProcessor& p, const char* id, bool hold) : juce::Button(text), proc_(p), id_(id), hold_(hold) {}
  void paintButton(juce::Graphics& g, bool, bool down) override {
    const bool lit = hold_ ? down : proc_.apvts.getRawParameterValue(id_)->load() > 0.5f;
    auto b = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(juce::Colours::black);
    g.fillRoundedRectangle(b, 7.0f);
    g.setColour(lit ? kPadBlueLit : kPadBlue);
    g.fillRoundedRectangle(b.reduced(2.5f), 5.0f);
    g.setColour(lit ? juce::Colours::black : juce::Colours::white);
    g.setFont(font(13.0f, true));
    g.drawText(getButtonText(), b, juce::Justification::centred);
  }
  void clicked() override {
    if (hold_) return;
    set(proc_.apvts.getRawParameterValue(id_)->load() > 0.5f ? 0.0f : 1.0f);
  }
  void buttonStateChanged() override {
    if (hold_) set(isDown() ? 1.0f : 0.0f);
    repaint();
  }

 private:
  void set(float v) {
    if (auto* p = proc_.apvts.getParameter(id_)) p->setValueNotifyingHost(p->convertTo0to1(v));
  }
  MonzaProcessor& proc_;
  const char* id_;
  bool hold_;
};

}  // namespace

class AksContent : public juce::Component {
 public:
  explicit AksContent(MonzaProcessor& p);
  ~AksContent() override {
    for (auto& k : knobs_) k->setLookAndFeel(nullptr);
  }
  void paint(juce::Graphics& g) override;
  void resized() override {}
  void tick();
  int designHeight() const { return keysOpen_ ? kH : kHClosed; }
  std::function<void()> onToggle;   // the editor resizes the window when the keyboard is shown or hidden

 private:
  struct Spec { const char* id; int x, y; float r; bool dial; juce::uint32 cap; const char* label; };
  void addKnob(const Spec& s);
  void addLever(const char* id, int x, int y);
  void addToggle(juce::ToggleButton& b, std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att, const char* id,
                 const char* text, juce::Rectangle<int> r);
  void addPad(const char* text, const char* id, bool hold, juce::Rectangle<int> r);

  struct Led : public juce::Component {
    explicit Led(MonzaProcessor& pp) : p(pp) {}
    void paint(juce::Graphics& g) override {
      const bool on = p.apvts.getRawParameterValue("env_trigger")->load() > 0.5f;
      g.setColour(juce::Colour(0xff222222));
      g.fillEllipse(getLocalBounds().toFloat());
      g.setColour(on ? juce::Colour(0xffff3b2a) : juce::Colour(0xff6a1410));
      g.fillEllipse(getLocalBounds().toFloat().reduced(3.0f));
    }
    MonzaProcessor& p;
  };

  MonzaProcessor& proc_;
  PanelLnF lnf_;
  std::vector<Spec> specs_;
  std::vector<std::unique_ptr<Knob>> knobs_;
  std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sAtt_;
  std::vector<std::unique_ptr<Lever>> levers_;
  std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> bAtt_;
  std::vector<std::unique_ptr<PadButton>> pads_;
  MatrixGrid grid_;
  juce::ComboBox pinType_, layout_, ksSync_, ksDiv_;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> layoutAtt_, ksSyncAtt_, ksDivAtt_;
  juce::Slider tol_, leak_, ksBase_;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tolAtt_, leakAtt_, ksBaseAtt_;
  juce::ToggleButton slew_, seqOut_, trigger_, midi_, toInputs_;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> slewAtt_, seqOutAtt_, triggerAtt_, midiAtt_, toInputsAtt_;
  Pad attack_;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attackAtt_;
  MeterView meter_;
  Stick stick_;
  Led led_;
  KsKeys keys_;
  juce::TextButton keysBtn_;
  bool keysOpen_ = true;
  KsBar bar_;
  juce::Label ksStatus_;
};

void AksContent::addKnob(const Spec& s) {
  auto k = std::make_unique<Knob>(s.r, s.dial);
  k->setLookAndFeel(&lnf_);
  k->getProperties().set("cap", static_cast<int>(s.cap));
  if (juce::String(s.id).startsWith("ks_")) k->getProperties().set("ink", static_cast<int>(kLidText.getARGB()));
  const int half = static_cast<int>(s.r) + 28;
  k->setBounds(juce::Rectangle<int>(2 * half, 2 * half).withCentre(P(s.x, s.y)));
  sAtt_.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc_.apvts, s.id, *k));
  addAndMakeVisible(*k);
  knobs_.push_back(std::move(k));
}

void AksContent::addLever(const char* id, int x, int y) {
  auto l = std::make_unique<Lever>();
  l->setBounds(juce::Rectangle<int>(24, 38).withCentre(P(x, y)));
  bAtt_.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc_.apvts, id, *l));
  addAndMakeVisible(*l);
  levers_.push_back(std::move(l));
}

void AksContent::addToggle(juce::ToggleButton& b, std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att, const char* id,
                           const char* text, juce::Rectangle<int> r) {
  b.setButtonText(text);
  b.setColour(juce::ToggleButton::textColourId, kLidText);
  b.setColour(juce::ToggleButton::tickColourId, kLidText);
  b.setBounds(r);
  att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc_.apvts, id, b);
  addAndMakeVisible(b);
}

void AksContent::addPad(const char* text, const char* id, bool hold, juce::Rectangle<int> r) {
  auto b = std::make_unique<PadButton>(text, proc_, id, hold);
  b->setBounds(r);
  addAndMakeVisible(*b);
  pads_.push_back(std::move(b));
}

AksContent::AksContent(MonzaProcessor& p)
    : proc_(p), grid_(p), meter_(p), stick_(p), led_(p), keys_(p), bar_(p) {
  setSize(kW, kH);
  specs_ = {
      {"filter_freq", 614, 275, 22, false, kCapBlue, "filter freq."},
      {"filter_response", 708, 275, 22, false, kCapYellow, "response"},
      {"filter_level", 800, 275, 22, false, kCapWhite, "filter level"},
      {"ring_level", 910, 275, 22, false, kCapWhite, "ring mod level"},
      {"osc1_freq", 232, 388, 28, true, 0xff1c1c1c, "OSC 1 frequency"},
      {"osc1_shape", 328, 388, 22, false, kCapGreen, "shape"},
      {"osc1_sine_level", 437, 388, 22, false, kCapWhite, "sine"},
      {"osc1_ramp_level", 546, 388, 22, false, kCapWhite, "ramp"},
      {"env_attack", 653, 390, 22, false, kCapRed, "attack"},
      {"env_on", 757, 390, 22, false, kCapRed, "on"},
      {"env_decay", 864, 390, 22, false, kCapRed, "decay"},
      {"env_off", 973, 390, 22, false, kCapRed, "off"},
      {"env_trapezoid_level", 1088, 390, 22, false, kCapWhite, "trapezoid"},
      {"env_signal_level", 1198, 390, 22, false, kCapWhite, "signal"},
      {"osc2_freq", 232, 505, 28, true, 0xff1c1c1c, "OSC 2 frequency"},
      {"osc2_shape", 328, 505, 22, false, kCapGreen, "shape"},
      {"osc2_pulse_level", 437, 505, 22, false, kCapWhite, "pulse"},
      {"osc2_tri_level", 542, 505, 22, false, kCapWhite, "tri-ramp"},
      {"osc3_freq", 232, 626, 28, true, 0xff1c1c1c, "OSC 3 frequency"},
      {"osc3_shape", 328, 626, 22, false, kCapGreen, "shape"},
      {"osc3_square_level", 435, 626, 22, false, kCapWhite, "square"},
      {"osc3_tri_level", 542, 626, 22, false, kCapWhite, "tri-ramp"},
      {"noise_colour", 232, 745, 22, false, kCapBlue, "colour"},
      {"noise_level", 330, 745, 22, false, kCapWhite, "level"},
      {"out1_filter", 437, 745, 22, false, kCapYellow, "ch. 1"},
      {"out2_filter", 543, 745, 22, false, kCapYellow, "ch. 2"},
      {"out1_level", 232, 868, 22, false, kCapWhite, "level"},
      {"out1_pan", 327, 868, 22, false, kCapGreen, "pan"},
      {"out2_pan", 438, 868, 22, false, kCapGreen, "pan"},
      {"out2_level", 544, 868, 22, false, kCapWhite, "level"},
      {"reverb_mix", 1087, 518, 22, false, kCapGreen, "mix"},
      {"reverb_level", 1200, 518, 22, false, kCapWhite, "level"},
      {"in1_level", 1085, 640, 22, false, kCapWhite, "channel 1"},
      {"in2_level", 1207, 640, 22, false, kCapWhite, "channel 2"},
      {"joy_range_x", 1047, 845, 16, false, kCapGreen, "range  <->"},
      {"joy_range_y", 1227, 845, 16, false, kCapGreen, "range  ^v"},
  };
  for (const auto& s : specs_) addKnob(s);
  addLever("meter_control", 508, 262);
  addLever("in1_mic", 1085, 702);
  addLever("in2_mic", 1207, 702);

  // Pin matrix with the pin type and layout selectors just below it.
  grid_.setBounds(R(600, 452, 405, 350));
  addAndMakeVisible(grid_);
  pinType_.addItemList({"White pin (2k7 5%)", "Red pin (2k7 2%)", "Green pin (attenuator)"}, 1);
  pinType_.setSelectedId(1);
  pinType_.onChange = [this] { grid_.currentType = static_cast<monza::PinType>(pinType_.getSelectedId()); };
  pinType_.setBounds(R(606, 815, 195, 26));
  addAndMakeVisible(pinType_);
  if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(proc_.apvts.getParameter("matrix_layout"))) {
    layout_.addItemList(choice->choices, 1);
    layoutAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc_.apvts, "matrix_layout", layout_);
  }
  layout_.setBounds(R(808, 815, 195, 26));
  addAndMakeVisible(layout_);

  attack_.setBounds(juce::Rectangle<int>(44, 44).withCentre(P(1137, 938)));
  attackAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc_.apvts, "env_trigger", attack_);
  addAndMakeVisible(attack_);
  stick_.setBounds(juce::Rectangle<int>(96, 96).withCentre(P(1137, 850)));
  addAndMakeVisible(stick_);
  meter_.setBounds(R(350, 207, 105, 105));
  addAndMakeVisible(meter_);
  led_.setBounds(juce::Rectangle<int>(18, 18).withCentre(P(707, 352)));
  addAndMakeVisible(led_);

  // ---- Key cover (lid): extras of this plugin, KS pads and settings, status, 30-key keyboard ----
  auto slider = [&](juce::Slider& s, std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att, const char* id,
                    juce::Rectangle<int> r) {
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 46, 20);
    s.setColour(juce::Slider::textBoxTextColourId, kLidText);
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff666666));
    s.setBounds(r);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc_.apvts, id, s);
    addAndMakeVisible(s);
  };
  slider(tol_, tolAtt_, "tolerance", D(60, 960, 250, 22));
  slider(leak_, leakAtt_, "osc3_leak", D(340, 960, 250, 22));
  addToggle(slew_, slewAtt_, "filter_slew", "Filter CV slew (original)", D(640, 958, 260, 26));

  addPad("+1", "ks_t1", false, D(60, 1008, 60, 34));
  addPad("+2", "ks_t2", false, D(128, 1008, 60, 34));
  addPad("+4", "ks_t4", false, D(196, 1008, 60, 34));
  addPad("+7", "ks_t7", false, D(264, 1008, 60, 34));
  addPad("Stop", "ks_stop", false, D(360, 1008, 80, 34));
  addPad("Play", "ks_play", false, D(448, 1008, 80, 34));
  addPad("Record", "ks_record", false, D(536, 1008, 90, 34));
  addPad("Random", "ks_random", true, D(650, 1008, 110, 34));

  ksStatus_.setColour(juce::Label::textColourId, kLidText);
  ksStatus_.setBounds(D(790, 1004, 350, 22));
  addAndMakeVisible(ksStatus_);
  bar_.setBounds(D(790, 1032, 350, 10));
  addAndMakeVisible(bar_);

  {
    // KS clock speed and pitch spread as small knobs on the lid (positions in photo coordinates + 125/60 offset).
    const Spec ck{"ks_clock", 110 + 125, 1130 + 60, 22, false, kCapWhite, "clock speed"};
    const Spec sp{"ks_spread", 250 + 125, 1130 + 60, 22, false, kCapWhite, "pitch spread"};
    addKnob(ck);
    addKnob(sp);
    specs_.push_back(ck);
    specs_.push_back(sp);
  }
  ksSync_.addItemList({"Free (knob)", "Host tempo", "Host tempo, Play at bar"}, 1);
  ksSyncAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc_.apvts, "ks_sync", ksSync_);
  ksSync_.setBounds(D(350, 1075, 230, 26));
  addAndMakeVisible(ksSync_);
  ksDiv_.addItemList({"1/4", "1/8", "1/16", "1/32"}, 1);
  ksDivAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc_.apvts, "ks_div", ksDiv_);
  ksDiv_.setBounds(D(350, 1104, 110, 26));
  addAndMakeVisible(ksDiv_);
  slider(ksBase_, ksBaseAtt_, "ks_base", D(350, 1158, 230, 22));
  addToggle(seqOut_, seqOutAtt_, "ks_seq_out", "Output: sequencer (off = realtime)", D(620, 1072, 380, 24));
  addToggle(trigger_, triggerAtt_, "ks_trigger", "Envelope trigger", D(620, 1098, 380, 24));
  addToggle(midi_, midiAtt_, "ks_midi", "MIDI plays the keys", D(620, 1124, 380, 24));
  addToggle(toInputs_, toInputsAtt_, "ks_to_inputs", "Output to Input 1 (pitch) and 2 (dynamic)", D(620, 1150, 420, 24));

  keys_.setBounds(D(60, 1215, 1080, 180));
  addAndMakeVisible(keys_);

  keysBtn_.setButtonText("Hide keyboard");
  keysBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff333333));
  keysBtn_.setColour(juce::TextButton::textColourOffId, kLidText);
  keysBtn_.setBounds(D(990, 936, 150, 26));
  keysBtn_.onClick = [this] {
    keysOpen_ = !keysOpen_;
    keys_.setVisible(keysOpen_);
    keysBtn_.setButtonText(keysOpen_ ? "Hide keyboard" : "Show keyboard");
    setSize(kW, designHeight());
    if (onToggle) onToggle();
  };
  addAndMakeVisible(keysBtn_);
}

void AksContent::tick() {
  meter_.repaint();
  stick_.repaint();
  grid_.repaint();
  led_.repaint();
  bar_.repaint();
  for (auto& b : pads_) b->repaint();
  const int mode = proc_.ksMode();
  ksStatus_.setText(juce::String("KS: ") + (mode == 1 ? "recording" : mode == 2 ? "playing" : "idle") + "   step " +
                        juce::String(proc_.ksPosition()),
                    juce::dontSendNotification);
}

void AksContent::paint(juce::Graphics& g) {
  // Black plastic case with a faint sheen, the grey metal panel on top and the key cover below.
  g.setGradientFill(juce::ColourGradient(juce::Colour(0xff262626), 0.0f, 0.0f, juce::Colour(0xff0c0c0c), 0.0f, static_cast<float>(designHeight()), false));
  g.fillAll();
  g.setColour(juce::Colours::white.withAlpha(0.14f));
  g.drawRoundedRectangle(3.0f, 3.0f, static_cast<float>(kW - 6), static_cast<float>(designHeight() - 6), 20.0f, 2.0f);
  const auto panel = R(175, 100, 1095, 865);
  g.setColour(kPanelGrey);
  g.fillRect(panel);
  g.setColour(kPanelEdge);
  g.drawRect(panel, 2);
  const auto lid = D(40, 925, 1120, designHeight() - 925 - 20);
  g.setColour(kLidBlack);
  g.fillRoundedRectangle(lid.toFloat(), 14.0f);
  g.setColour(juce::Colours::white.withAlpha(0.10f));
  g.drawRoundedRectangle(lid.toFloat(), 14.0f, 1.5f);

  // Row and column rules of the panel.
  auto hline = [&](int x0, int x1, int y) {
    g.setColour(kInk);
    g.drawLine(static_cast<float>(x0 - 125), static_cast<float>(y - 60), static_cast<float>(x1 - 125), static_cast<float>(y - 60), 1.5f);
  };
  auto vline = [&](int x, int y0, int y1) {
    g.setColour(kInk);
    g.drawLine(static_cast<float>(x - 125), static_cast<float>(y0 - 60), static_cast<float>(x - 125), static_cast<float>(y1 - 60), 1.5f);
  };
  auto legend = [&](const juce::String& t, int cx, int y, int w) {   // title sitting on its rule
    g.setColour(kPanelGrey);
    g.fillRect(R(cx - w / 2, y - 9, w, 18));
    g.setColour(kInk);
    g.setFont(font(13.0f, true));
    g.drawText(t, R(cx - w / 2, y - 9, w, 18), juce::Justification::centred);
  };
  hline(175, 600, 314); hline(175, 600, 430); hline(175, 600, 551); hline(175, 600, 671); hline(175, 600, 789);
  hline(600, 1270, 314); hline(1005, 1270, 439); hline(1005, 1270, 565); hline(1005, 1270, 750);
  vline(600, 314, 965); vline(1005, 439, 965);
  vline(852, 105, 314); vline(555, 105, 314);
  legend("OSCILLATOR 1", 390, 314, 130); legend("OSCILLATOR 2", 390, 430, 130); legend("OSCILLATOR 3", 390, 551, 130);
  legend("NOISE GENERATOR", 275, 671, 160); legend("OUTPUT FILTER", 490, 671, 130);
  legend("CHANNEL 1  -  OUTPUT  -  CHANNEL 2", 385, 789, 270);
  legend("ENVELOPE SHAPER", 900, 314, 150);
  legend("REVERBERATION", 1138, 439, 130); legend("INPUT LEVEL", 1138, 565, 110); legend("RANGE", 1138, 750, 70);

  // Jacks along the top (decoration only: the real connections are the matrix and the plugin ports).
  static const struct { int x; const char* t; } jacks[] = {
      {318, "spare"},  {368, "phones"},  {420, "scope"},    {480, "left"},     {528, "right"},
      {582, "ch.1 ctl"}, {638, "ch.2 ctl"}, {776, "ch.1 in"}, {828, "ch.2 in"}, {884, "mic 1"}, {936, "mic 2"}};
  for (const auto& j : jacks) {
    g.setColour(juce::Colour(0xff111111));
    g.fillEllipse(juce::Rectangle<float>(34.0f, 34.0f).withCentre(P(j.x, 150).toFloat()));
    g.setColour(juce::Colour(0xff777777));
    g.drawEllipse(juce::Rectangle<float>(34.0f, 34.0f).withCentre(P(j.x, 150).toFloat()), 1.5f);
    g.setColour(juce::Colour(0xff333333));
    g.fillEllipse(juce::Rectangle<float>(14.0f, 14.0f).withCentre(P(j.x, 150).toFloat()));
    g.setColour(kGrey);
    g.setFont(font(11.0f));
    g.drawText(j.t, R(j.x - 32, 174, 64, 14), juce::Justification::centred);
  }
  g.setColour(kGrey);
  g.setFont(font(12.0f));
  g.setFont(font(11.0f));
  g.drawText("control voltages", R(466, 228, 80, 14), juce::Justification::centred);
  g.drawText("signal levels", R(466, 292, 80, 14), juce::Justification::centred);

  // Captions above every knob.
  g.setFont(font(13.0f));
  for (const auto& s : specs_) {
    const auto pt = P(s.x, s.y);
    g.setColour(juce::String(s.id).startsWith("ks_") ? kLidText : kInk);
    g.drawText(s.label, juce::Rectangle<int>(130, 16).withCentre({pt.x, pt.y - static_cast<int>(s.r) - 34}), juce::Justification::centred);
  }
  g.setFont(font(12.0f));
  g.drawText("mic", juce::Rectangle<int>(40, 14).withCentre(P(1085, 727)), juce::Justification::centred);
  g.drawText("mic", juce::Rectangle<int>(40, 14).withCentre(P(1207, 727)), juce::Justification::centred);
  g.drawText("attack", juce::Rectangle<int>(70, 14).withCentre(P(1137, 908)), juce::Justification::centred);

  // Lid captions.
  g.setColour(kLidText);
  g.setFont(font(13.0f));
  g.drawText("Component tolerance", D(60, 940, 250, 18), juce::Justification::centredLeft);
  g.drawText("Osc 3 leak into Osc 2 (defect)", D(340, 940, 250, 18), juce::Justification::centredLeft);
  g.drawText("transpose", D(60, 990, 270, 16), juce::Justification::centredLeft);
  g.drawText("KS clock", D(350, 1056, 230, 16), juce::Justification::centredLeft);
  g.drawText("step (host tempo)", D(470, 1108, 130, 18), juce::Justification::centredLeft);
  g.drawText("lowest key (MIDI note)", D(350, 1138, 230, 16), juce::Justification::centredLeft);
}

AksEditor::AksEditor(MonzaProcessor& p) : AudioProcessorEditor(p), content_(std::make_unique<AksContent>(p)) {
  addAndMakeVisible(*content_);
  setResizable(true, true);
  getConstrainer()->setFixedAspectRatio(static_cast<double>(kW) / kH);
  setResizeLimits(480, 576, 1500, 1800);
  setSize(720, 864);
  content_->onToggle = [this] {
    // Keep the width, change the height to the new aspect ratio (keyboard shown or folded away).
    const double h = content_->designHeight();
    getConstrainer()->setFixedAspectRatio(static_cast<double>(kW) / h);
    setResizeLimits(480, juce::roundToInt(480.0 * h / kW), 1500, juce::roundToInt(1500.0 * h / kW));
    setSize(getWidth(), juce::roundToInt(getWidth() * h / kW));
  };
  startTimerHz(20);
}

AksEditor::~AksEditor() { stopTimer(); }

void AksEditor::paint(juce::Graphics& g) { g.fillAll(juce::Colour(0xff111111)); }

void AksEditor::resized() {
  const float s = static_cast<float>(getWidth()) / static_cast<float>(kW);
  content_->setTransform(juce::AffineTransform::scale(s));
  content_->setTopLeftPosition(0, 0);
}

void AksEditor::timerCallback() { content_->tick(); }
