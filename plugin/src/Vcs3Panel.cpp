#include "Vcs3Panel.h"

#include <cmath>
#include <vector>

#include "MatrixEditor.h"   // MatrixGrid (the clickable pin matrix)

namespace {
constexpr int kW = 1200, kH = 1420;           // design size; the editor scales it
// Positions below are in the coordinates of the reference photo; the wood frame starts at (100, 100).
juce::Point<int> P(int x, int y) { return {x - 100, y - 100}; }
juce::Rectangle<int> R(int x, int y, int w, int h) { return {x - 100, y - 100, w, h}; }

const juce::Colour kWood(0xff6b4126), kWoodDark(0xff4a2b16), kMetal(0xffdcdcd8), kMetalLow(0xffe8e8e5),
    kInk(0xff1b1b1b), kGrey(0xff555555);

// Procedural wood: lengthwise grain with a few warped growth rings and fine pores (built once).
float woodHash(int x, int y) {
  unsigned h = static_cast<unsigned>(x) * 374761393u + static_cast<unsigned>(y) * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return static_cast<float>((h ^ (h >> 16)) & 0xffffu) / 65535.0f;
}
// Smooth value noise in 0..1; the seed shifts the lattice so each layer is independent.
float woodNoise(float x, float y, int seed) {
  const int ox = seed * 7919, oy = seed * 104729;
  const int xi = static_cast<int>(std::floor(x)), yi = static_cast<int>(std::floor(y));
  const float fx = x - static_cast<float>(xi), fy = y - static_cast<float>(yi);
  const float sx = fx * fx * (3.0f - 2.0f * fx), sy = fy * fy * (3.0f - 2.0f * fy);
  const float a = woodHash(xi + ox, yi + oy), b = woodHash(xi + 1 + ox, yi + oy);
  const float c = woodHash(xi + ox, yi + 1 + oy), d = woodHash(xi + 1 + ox, yi + 1 + oy);
  const float top = a + (b - a) * sx, bot = c + (d - c) * sx;
  return top + (bot - top) * sy;
}
// Straight lengthwise grain with gently wandering growth rings and fine pores (tuned in a prototype).
juce::Image makeWood(int w, int h) {
  juce::Image img(juce::Image::RGB, w, h, false);
  juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
  const juce::Colour light(0xff9a6236), dark(0xff3a1d0b);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      const float fx = static_cast<float>(x), fy = static_cast<float>(y);
      const float warp = woodNoise(fx * 0.003f, fy * 0.0006f, 1) * 10.0f + woodNoise(fx * 0.012f, fy * 0.002f, 2) * 1.6f +
                         woodNoise(fx * 0.06f, fy * 0.006f, 3) * 0.35f;
      const float ring = fx * 0.028f + warp + woodNoise(fx * 0.005f, fy * 0.001f, 9) * fx * 0.012f;
      const float f = ring - std::floor(ring);
      const float band = f < 0.8f ? std::pow(f / 0.8f, 1.5f) : (1.0f - f) / 0.2f;   // slow darkening, sharp edge
      const float streak = 0.6f * woodNoise(fx * 0.45f, fy * 0.004f, 4) + 0.4f * woodNoise(fx * 0.9f, fy * 0.008f, 5);
      const float cloud = woodNoise(fx * 0.004f, fy * 0.004f, 6);
      const float t = juce::jlimit(0.0f, 1.0f, 0.12f + 0.42f * band + 0.30f * streak + 0.14f * cloud);
      bd.setPixelColour(x, y, light.interpolatedWith(dark, t));
    }
  return img;
}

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
    const auto c = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h)).getCentre();
    g.setFont(font(r * 0.42f));
    for (int i = 0; i <= 10; ++i) {
      const float a = a0 + (a1 - a0) * static_cast<float>(i) / 10.0f;
      const float sn = std::sin(a), cs = -std::cos(a);
      g.setColour(kInk);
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
    g.setColour(juce::Colour(0xff1c1c1c));
    g.fillEllipse(kb.reduced(r * 0.28f));
    const float a = a0 + pos * (a1 - a0);
    g.setColour(juce::Colours::white);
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
}  // namespace

class Vcs3Content : public juce::Component {
 public:
  explicit Vcs3Content(MonzaProcessor& p);
  ~Vcs3Content() override {
    for (auto& k : knobs_) k->setLookAndFeel(nullptr);
  }
  void paint(juce::Graphics& g) override;
  void resized() override {}
  void tick() {
    meter_.repaint();
    stick_.repaint();
    grid_.repaint();
    led_.repaint();
  }

 private:
  struct Spec { const char* id; int x, y; float r; bool dial; };
  void addKnob(const Spec& s);
  void addLever(const char* id, int x, int y);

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
  juce::Image wood_;
  std::vector<std::unique_ptr<Knob>> knobs_;
  std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sAtt_;
  std::vector<std::unique_ptr<Lever>> levers_;
  std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> bAtt_;
  MatrixGrid grid_;
  juce::ComboBox pinType_, layout_;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> layoutAtt_;
  juce::Slider tol_, leak_;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tolAtt_, leakAtt_;
  juce::ToggleButton slew_;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> slewAtt_;
  Pad attack_;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attackAtt_;
  MeterView meter_;
  Stick stick_;
  Led led_;
};

void Vcs3Content::addKnob(const Spec& s) {
  auto k = std::make_unique<Knob>(s.r, s.dial);
  k->setLookAndFeel(&lnf_);
  const int half = static_cast<int>(s.r) + 28;
  k->setBounds(juce::Rectangle<int>(2 * half, 2 * half).withCentre(P(s.x, s.y)));
  sAtt_.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc_.apvts, s.id, *k));
  addAndMakeVisible(*k);
  knobs_.push_back(std::move(k));
}

void Vcs3Content::addLever(const char* id, int x, int y) {
  auto l = std::make_unique<Lever>();
  l->setBounds(juce::Rectangle<int>(24, 38).withCentre(P(x, y)));
  bAtt_.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc_.apvts, id, *l));
  addAndMakeVisible(*l);
  levers_.push_back(std::move(l));
}

Vcs3Content::Vcs3Content(MonzaProcessor& p) : proc_(p), grid_(p), meter_(p), stick_(p), led_(p) {
  setSize(kW, kH);
  wood_ = makeWood(kW, kH);
  static const Spec specs[] = {
      {"osc1_freq", 225, 285, 36, true},  {"osc1_shape", 355, 290, 27, false}, {"osc1_sine_level", 490, 290, 27, false},
      {"osc1_ramp_level", 612, 290, 27, false},
      {"osc2_freq", 245, 470, 36, true},  {"osc2_shape", 370, 470, 27, false}, {"osc2_pulse_level", 500, 470, 27, false},
      {"osc2_tri_level", 612, 470, 27, false},
      {"osc3_freq", 275, 630, 36, true},  {"osc3_shape", 385, 630, 27, false}, {"osc3_square_level", 525, 630, 27, false},
      {"osc3_tri_level", 630, 630, 27, false},
      {"noise_colour", 300, 785, 27, false}, {"noise_level", 405, 775, 27, false},
      {"in1_level", 525, 775, 27, false},  {"in2_level", 630, 775, 27, false},
      {"out1_filter", 770, 775, 27, false}, {"out2_filter", 885, 775, 27, false},
      {"ring_level", 765, 285, 27, false},
      {"filter_freq", 920, 285, 40, false}, {"filter_response", 1050, 290, 27, false}, {"filter_level", 1160, 290, 27, false},
      {"env_attack", 770, 470, 27, false}, {"env_on", 885, 470, 27, false}, {"env_decay", 1030, 470, 27, false},
      {"env_off", 1145, 470, 27, false},
      {"reverb_mix", 770, 630, 27, false}, {"reverb_level", 880, 630, 27, false},
      {"env_trapezoid_level", 1015, 630, 27, false}, {"env_signal_level", 1125, 630, 27, false},
      {"joy_range_x", 915, 970, 27, false}, {"joy_range_y", 790, 1090, 27, false},
      {"out1_level", 770, 1330, 42, false}, {"out1_pan", 895, 1340, 27, false},
      {"out2_pan", 1040, 1330, 27, false}, {"out2_level", 1155, 1330, 42, false},
  };
  for (const auto& s : specs) addKnob(s);
  addLever("in1_mic", 560, 838);
  addLever("in2_mic", 665, 838);
  addLever("meter_control", 1125, 800);

  // Matrix, pin type, layout and the extras the original does not have.
  grid_.setBounds(R(160, 905, 520, 420));   // stops left of the range/output controls
  addAndMakeVisible(grid_);
  pinType_.addItemList({"White pin (2k7 5%)", "Red pin (2k7 2%)", "Green pin (attenuator)"}, 1);
  pinType_.setSelectedId(1);
  pinType_.onChange = [this] { grid_.currentType = static_cast<monza::PinType>(pinType_.getSelectedId()); };
  pinType_.setBounds(R(170, 1335, 230, 30));
  addAndMakeVisible(pinType_);
  if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(proc_.apvts.getParameter("matrix_layout"))) {
    layout_.addItemList(choice->choices, 1);
    layoutAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc_.apvts, "matrix_layout", layout_);
  }
  layout_.setBounds(R(410, 1335, 230, 30));
  addAndMakeVisible(layout_);
  tol_.setSliderStyle(juce::Slider::LinearHorizontal);
  tol_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 46, 20);
  tol_.setColour(juce::Slider::textBoxTextColourId, kInk);
  tol_.setColour(juce::Slider::textBoxOutlineColourId, kGrey);
  tol_.setBounds(R(170, 1392, 250, 24));
  tolAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc_.apvts, "tolerance", tol_);
  addAndMakeVisible(tol_);
  leak_.setSliderStyle(juce::Slider::LinearHorizontal);
  leak_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 46, 20);
  leak_.setColour(juce::Slider::textBoxTextColourId, kInk);
  leak_.setColour(juce::Slider::textBoxOutlineColourId, kGrey);
  leak_.setBounds(R(440, 1392, 250, 24));
  leakAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc_.apvts, "osc3_leak", leak_);
  addAndMakeVisible(leak_);
  slew_.setButtonText("Filter CV slew (original)");
  slew_.setColour(juce::ToggleButton::textColourId, kInk);
  slew_.setColour(juce::ToggleButton::tickColourId, kInk);
  slew_.setBounds(R(170, 1424, 300, 26));
  slewAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc_.apvts, "filter_slew", slew_);
  addAndMakeVisible(slew_);

  attack_.setBounds(juce::Rectangle<int>(52, 52).withCentre(P(1070, 1090)));
  attackAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc_.apvts, "env_trigger", attack_);
  addAndMakeVisible(attack_);
  stick_.setBounds(juce::Rectangle<int>(170, 170).withCentre(P(940, 1090)));
  addAndMakeVisible(stick_);
  meter_.setBounds(R(960, 735, 135, 118));
  addAndMakeVisible(meter_);
  led_.setBounds(juce::Rectangle<int>(20, 20).withCentre(P(830, 405)));
  addAndMakeVisible(led_);
}

void Vcs3Content::paint(juce::Graphics& g) {
  // Wood frame and the two metal panels.
  g.drawImageAt(wood_, 0, 0);
  const auto upper = R(150, 170, 1100, 712), lower = R(150, 895, 1100, 585);
  // The panels sit recessed in the wooden case: soft shadow around them, a light edge on the case itself.
  for (int i = 1; i <= 10; ++i) {
    g.setColour(juce::Colours::black.withAlpha(0.30f * (1.0f - static_cast<float>(i) / 11.0f)));
    g.drawRect(upper.expanded(i), 1);
    g.drawRect(lower.expanded(i), 1);
  }
  g.setColour(juce::Colours::black.withAlpha(0.55f));
  g.drawRect(0, 0, kW, kH, 3);
  g.setColour(juce::Colours::white.withAlpha(0.18f));
  g.drawRect(3, 3, kW - 6, kH - 6, 2);
  g.setColour(juce::Colours::black.withAlpha(0.35f));
  g.drawRect(6, 6, kW - 12, kH - 12, 1);
  g.setColour(kMetal);
  g.fillRect(upper);
  g.setColour(kMetalLow);
  g.fillRect(lower);
  g.setColour(juce::Colour(0xff9a9a96));
  g.drawRect(upper, 2);
  g.drawRect(lower, 2);

  auto line = [&](int x0, int y0, int x1, int y1) { g.setColour(kInk); g.drawLine(static_cast<float>(x0 - 100), static_cast<float>(y0 - 100), static_cast<float>(x1 - 100), static_cast<float>(y1 - 100), 2.0f); };
  line(150, 355, 1250, 355); line(150, 528, 1250, 528); line(150, 686, 1250, 686);
  line(697, 170, 697, 880); line(850, 170, 850, 355); line(470, 686, 470, 880); line(705, 686, 705, 880);
  line(945, 686, 945, 880); line(955, 528, 955, 686);

  auto header = [&](const juce::String& t, int x, int y, int w) {
    g.setColour(kInk);
    g.fillRect(R(x, y, w, 22));
    g.setColour(juce::Colours::white);
    g.setFont(font(15.0f, true));
    g.drawText(t, R(x, y, w, 22), juce::Justification::centred);
  };
  auto cap = [&](const juce::String& t, int cx, int y, int w = 150, float size = 15.0f) {
    g.setColour(kInk);
    g.setFont(font(size));
    g.drawText(t, R(cx - w / 2, y, w, 18), juce::Justification::centred);
  };
  header("OSCILLATOR 1", 180, 180, 120);   cap("FREQUENCY", 225, 205, 120); cap("SHAPE", 355, 205, 90); cap("LEVEL  sine / ramp", 550, 205, 200);
  header("OSCILLATOR 2", 190, 366, 120);   cap("FREQUENCY", 245, 391, 120); cap("SHAPE", 370, 391, 90); cap("LEVEL  pulse / tri-ramp", 556, 391, 220);
  header("OSCILLATOR 3", 205, 540, 120);   cap("FREQUENCY", 275, 566, 120); cap("SHAPE", 385, 566, 90); cap("LEVEL  square / tri-ramp", 578, 566, 230);
  header("NOISE GENERATOR", 235, 695, 215); cap("COLOUR", 300, 720, 100); cap("LEVEL", 405, 720, 100);
  header("INPUT LEVEL", 480, 695, 150);    cap("CHANNEL 1", 525, 720, 100); cap("CHANNEL 2", 630, 720, 100);
  cap("mic", 560, 862, 40, 12.0f); cap("mic", 665, 862, 40, 12.0f);
  header("OUTPUT FILTER", 715, 695, 150);  cap("CHANNEL 1", 770, 720, 100); cap("CHANNEL 2", 885, 720, 100);
  header("RING MODULATOR", 715, 180, 125); cap("LEVEL", 765, 205, 80);
  header("FILTER / OSCILLATOR", 862, 180, 180); cap("FREQUENCY", 920, 205, 100); cap("RESPONSE", 1050, 205, 100); cap("LEVEL", 1160, 205, 80);
  cap("low pass", 1030, 335, 70, 11.0f); cap("osc", 1075, 335, 40, 11.0f);
  header("ENVELOPE SHAPER", 715, 366, 150); cap("ATTACK", 770, 391, 90); cap("ON", 885, 391, 60); cap("DECAY", 1030, 391, 90); cap("OFF", 1145, 391, 60);
  header("REVERBERATION", 722, 540, 150);  cap("MIX", 770, 566, 70); cap("LEVEL", 880, 566, 80);
  cap("TRAPEZOID", 1015, 566, 100); cap("SIGNAL", 1125, 566, 90); cap("LEVEL", 1070, 545, 100);
  cap("CONTROL VOLTAGES", 1125, 748, 120, 11.0f); cap("SIGNAL LEVELS", 1125, 838, 120, 11.0f);

  // Lower panel.
  g.setColour(kGrey);
  g.setFont(font(14.0f));
  g.drawText("RANGE  <->", R(850, 925, 130, 18), juce::Justification::centred);
  g.drawText("RANGE  ^v", R(735, 1040, 110, 18), juce::Justification::centred);
  g.drawText("ATTACK", R(1030, 1040, 80, 18), juce::Justification::centred);
  header("OUTPUT CH. 1", 725, 1250, 125); cap("LEVEL", 770, 1275, 80); cap("PAN", 895, 1285, 60);
  header("OUTPUT CH. 2", 985, 1250, 125); cap("PAN", 1040, 1275, 60); cap("LEVEL", 1155, 1275, 80);
  g.setColour(kGrey);
  g.setFont(font(13.0f));
  g.drawText("Component tolerance", R(170, 1372, 250, 18), juce::Justification::centredLeft);
  g.drawText("Osc 3 leak into Osc 2 (defect)", R(440, 1372, 250, 18), juce::Justification::centredLeft);
}

Vcs3Editor::Vcs3Editor(MonzaProcessor& p) : AudioProcessorEditor(p), content_(std::make_unique<Vcs3Content>(p)) {
  addAndMakeVisible(*content_);
  setResizable(true, true);
  getConstrainer()->setFixedAspectRatio(static_cast<double>(kW) / kH);
  setResizeLimits(480, 568, 1500, 1775);
  setSize(720, 852);
  startTimerHz(20);
}

Vcs3Editor::~Vcs3Editor() { stopTimer(); }

void Vcs3Editor::paint(juce::Graphics& g) { g.fillAll(kWoodDark); }

void Vcs3Editor::resized() {
  const float s = static_cast<float>(getWidth()) / static_cast<float>(kW);
  content_->setTransform(juce::AffineTransform::scale(s));
  content_->setTopLeftPosition(0, 0);
}

void Vcs3Editor::timerCallback() { content_->tick(); }
