#include "PluginProcessor.h"

#include <cmath>

#include "MatrixEditor.h"
#include "AksPanel.h"
#include "Vcs3Panel.h"

namespace {
using APF = juce::AudioParameterFloat;
using APB = juce::AudioParameterBool;
using APC = juce::AudioParameterChoice;
using Range = juce::NormalisableRange<float>;

std::unique_ptr<APF> knob(const juce::String& id, const juce::String& name, float def) {
  return std::make_unique<APF>(juce::ParameterID{id, 1}, name, Range(0.0f, 10.0f, 0.01f), def);
}
float value(const juce::AudioProcessorValueTreeState& s, const char* id) {
  return s.getRawParameterValue(id)->load();
}

#if defined(MONZA_PANEL_AKS)
constexpr int kDefaultLayout = 0;  // Synthi
#else
constexpr int kDefaultLayout = 0;  // VCS3 Mk2 uses the Synthi layout (deduced); Mk1 is optional
#endif
}  // namespace

MonzaProcessor::MonzaProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                         // Sidechain: carries the external inputs (input amps 1 and 2).
                         .withInput("Sidechain", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout()) {
  for (auto& p : pins_) p.store(0);
  startTimerHz(20);
}

void MonzaProcessor::timerCallback() {
  const uint32_t c = padClear_.exchange(0);
  if (!c) return;
  const char* ids[3] = {"ks_record", "ks_play", "ks_stop"};
  for (int i = 0; i < 3; ++i)
    if (c & (1u << i))
      if (auto* p = apvts.getParameter(ids[i])) p->setValueNotifyingHost(0.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout MonzaProcessor::createLayout() {
  juce::AudioProcessorValueTreeState::ParameterLayout l;
  for (int ch = 1; ch <= 2; ++ch) {
    const juce::String n(ch);
    l.add(knob("out" + n + "_level", "Output " + n + " level", 0.0f));
    l.add(knob("out" + n + "_filter", "Output " + n + " filter", 5.0f));
    l.add(knob("out" + n + "_pan", "Output " + n + " pan", ch == 1 ? 3.0f : 7.0f));
  }
  for (int ch = 1; ch <= 2; ++ch) {
    const juce::String n(ch);
    l.add(knob("in" + n + "_level", "Input " + n + " level", 0.0f));
    l.add(std::make_unique<APB>(juce::ParameterID{"in" + n + "_mic", 1}, "Input " + n + " mic", false));
  }
  const char* oscName[3] = {"Osc 1", "Osc 2", "Osc 3"};
  for (int i = 0; i < 3; ++i) {
    l.add(knob("osc" + juce::String(i + 1) + "_freq", juce::String(oscName[i]) + " frequency", 5.0f));
    l.add(knob("osc" + juce::String(i + 1) + "_shape", juce::String(oscName[i]) + " shape", 5.0f));
  }
  l.add(knob("osc1_sine_level", "Osc 1 sine level", 0.0f));
  l.add(knob("osc1_ramp_level", "Osc 1 ramp level", 0.0f));
  l.add(knob("osc2_pulse_level", "Osc 2 pulse level", 0.0f));
  l.add(knob("osc2_tri_level", "Osc 2 tri/ramp level", 0.0f));
  l.add(knob("osc3_square_level", "Osc 3 square level", 0.0f));
  l.add(knob("osc3_tri_level", "Osc 3 tri/ramp level", 0.0f));
  l.add(knob("noise_colour", "Noise colour", 5.0f));
  l.add(knob("noise_level", "Noise level", 0.0f));
  l.add(knob("filter_freq", "Filter frequency", 5.0f));
  l.add(knob("filter_response", "Filter response", 0.0f));
  l.add(knob("filter_level", "Filter level", 0.0f));
  l.add(std::make_unique<APB>(juce::ParameterID{"filter_slew", 1}, "Filter CV slew (original)", true));
  l.add(knob("ring_level", "Ring modulator level", 0.0f));
  l.add(knob("env_attack", "Envelope attack", 1.0f));
  l.add(knob("env_on", "Envelope on", 3.0f));
  l.add(knob("env_decay", "Envelope decay", 5.0f));
  l.add(knob("env_off", "Envelope off (10 = no recycling)", 10.0f));
  l.add(knob("env_signal_level", "Envelope signal level", 0.0f));
  l.add(knob("env_trapezoid_level", "Envelope trapezoid level", 0.0f));
  l.add(std::make_unique<APB>(juce::ParameterID{"env_trigger", 1}, "Envelope attack (button, hold)", false));
  l.add(knob("reverb_mix", "Reverb mix (starts at 2)", 0.0f));
  l.add(knob("reverb_level", "Reverb level", 0.0f));
  l.add(std::make_unique<APF>(juce::ParameterID{"osc3_leak", 1}, "Osc 3 leak into Osc 2 (defect)",
                              Range(0.0f, 1.0f, 0.01f), 0.0f));
  // KS: keyboard and sequencer (stage 7). Pads are on/off switches: Record, Play and Stop act when turned On.
  l.add(knob("ks_clock", "KS clock speed (when Free)", 5.0f));
  l.add(std::make_unique<APC>(juce::ParameterID{"ks_sync", 1}, "KS clock", juce::StringArray{"Free (knob)", "Host tempo", "Host tempo, Play at bar"}, 1));
  l.add(std::make_unique<APC>(juce::ParameterID{"ks_div", 1}, "KS step (host tempo)", juce::StringArray{"1/4", "1/8", "1/16", "1/32"}, 2));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_seq_out", 1}, "KS output: sequencer (Off = realtime)", false));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_trigger", 1}, "KS envelope trigger", true));
  l.add(knob("ks_spread", "KS pitch spread", 5.0f));
  l.add(std::make_unique<APF>(juce::ParameterID{"ks_base", 1}, "KS lowest key (MIDI note)", Range(0.0f, 127.0f, 1.0f), 48.0f));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_midi", 1}, "KS: MIDI plays the keys", false));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_to_inputs", 1}, "KS output to Input 1 (pitch) and 2 (dynamic)", false));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_record", 1}, "KS pad: Record", false));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_play", 1}, "KS pad: Play", false));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_stop", 1}, "KS pad: Stop", false));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_random", 1}, "KS pad: Random (hold)", false));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_t1", 1}, "KS transpose +1", false));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_t2", 1}, "KS transpose +2", false));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_t4", 1}, "KS transpose +4", false));
  l.add(std::make_unique<APB>(juce::ParameterID{"ks_t7", 1}, "KS transpose +7", false));
  l.add(std::make_unique<APF>(juce::ParameterID{"joy_x", 1}, "Joystick X", Range(-1.0f, 1.0f, 0.001f), 0.0f));
  l.add(std::make_unique<APF>(juce::ParameterID{"joy_y", 1}, "Joystick Y", Range(-1.0f, 1.0f, 0.001f), 0.0f));
  l.add(knob("joy_range_x", "Joystick range X", 10.0f));
  l.add(knob("joy_range_y", "Joystick range Y", 10.0f));
  l.add(std::make_unique<APB>(juce::ParameterID{"meter_control", 1}, "Meter: control volts", false));
  l.add(std::make_unique<APF>(juce::ParameterID{"tolerance", 1}, "Component tolerance",
                              Range(0.0f, 100.0f, 0.1f), 0.0f));
  l.add(std::make_unique<APC>(juce::ParameterID{"matrix_layout", 1}, "Matrix layout",
                              juce::StringArray{"Synthi / VCS3 Mk2", "VCS3 Mk1"}, kDefaultLayout));
  return l;
}

const juce::String MonzaProcessor::getName() const {
#if defined(MONZA_PANEL_AKS)
  return "Monza AKS";
#else
  return "Monza VCS3";
#endif
}

monza::EngineParams MonzaProcessor::readParams() const {
  monza::EngineParams p;
  const char* lv[2] = {"out1_level", "out2_level"};
  const char* fl[2] = {"out1_filter", "out2_filter"};
  const char* pn[2] = {"out1_pan", "out2_pan"};
  const char* il[2] = {"in1_level", "in2_level"};
  const char* im[2] = {"in1_mic", "in2_mic"};
  for (int i = 0; i < 2; ++i) {
    p.outLevel[i] = value(apvts, lv[i]);
    p.outFilter[i] = value(apvts, fl[i]);
    p.outPan[i] = value(apvts, pn[i]);
    p.inLevel[i] = value(apvts, il[i]);
    p.inMic[i] = value(apvts, im[i]) > 0.5f;
  }
  static const char* of[3] = {"osc1_freq", "osc2_freq", "osc3_freq"};
  static const char* os[3] = {"osc1_shape", "osc2_shape", "osc3_shape"};
  for (int i = 0; i < 3; ++i) { p.oscDial[i] = value(apvts, of[i]); p.oscShape[i] = value(apvts, os[i]); }
  static const char* wl[6] = {"osc1_sine_level", "osc1_ramp_level", "osc2_pulse_level",
                              "osc2_tri_level", "osc3_square_level", "osc3_tri_level"};
  for (int k = 0; k < 6; ++k) p.waveLevel[k] = value(apvts, wl[k]);
  p.noiseColour = value(apvts, "noise_colour");
  p.noiseLevel = value(apvts, "noise_level");
  p.osc3Leak = value(apvts, "osc3_leak");
  p.filterFreq = value(apvts, "filter_freq");
  p.filterResponse = value(apvts, "filter_response");
  p.filterLevel = value(apvts, "filter_level");
  p.filterSlew = value(apvts, "filter_slew") > 0.5f;
  p.ringLevel = value(apvts, "ring_level");
  p.envAttack = value(apvts, "env_attack");
  p.envOn = value(apvts, "env_on");
  p.envDecay = value(apvts, "env_decay");
  p.envOff = value(apvts, "env_off");
  p.envSignalLevel = value(apvts, "env_signal_level");
  p.envTrapezoidLevel = value(apvts, "env_trapezoid_level");
  p.envTrigger = value(apvts, "env_trigger") > 0.5f;
  p.reverbMix = value(apvts, "reverb_mix");
  p.reverbLevel = value(apvts, "reverb_level");
  p.ksSequencerOut = value(apvts, "ks_seq_out") > 0.5f;
  p.ksTrigger = value(apvts, "ks_trigger") > 0.5f;
  p.ksToInputs = value(apvts, "ks_to_inputs") > 0.5f;
  p.ksSpread = value(apvts, "ks_spread");
  p.ksBaseNote = static_cast<int>(value(apvts, "ks_base") + 0.5f);
  p.ksTranspose = (value(apvts, "ks_t1") > 0.5f ? 1 : 0) + (value(apvts, "ks_t2") > 0.5f ? 2 : 0) +
                  (value(apvts, "ks_t4") > 0.5f ? 4 : 0) + (value(apvts, "ks_t7") > 0.5f ? 7 : 0);
  p.joyX = value(apvts, "joy_x");
  p.joyY = value(apvts, "joy_y");
  p.joyRangeX = value(apvts, "joy_range_x");
  p.joyRangeY = value(apvts, "joy_range_y");
  p.meterControl = value(apvts, "meter_control") > 0.5f;
  p.tolerance = value(apvts, "tolerance");
  p.layout = static_cast<int>(value(apvts, "matrix_layout"));
  return p;
}

void MonzaProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
  engine_.setToleranceSeed(seed_.load());
  engine_.setParams(readParams());
  engine_.prepare(sampleRate);
  appliedVersion_ = 0;
  appliedSeed_ = seed_.load();
  heldCount_ = 0;
  engine_.setExternalGate(false);
  engine_.setMidiNote(60);
  ksKeysApplied_ = 0;
  ksKeysMask_.store(0);
  scratchBlock_ = std::max(64, samplesPerBlock);
  scratch_.assign(static_cast<size_t>(3 * scratchBlock_), 0.0f);
  setLatencySamples(monza::Engine::latencySamples());
}

bool MonzaProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
  if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
  const auto in = l.getChannelSet(true, 0);
  return in.isDisabled() || in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

void MonzaProcessor::setKsKey(int key, bool down, float velocity) {
  if (key < 0 || key >= 30) return;
  if (down) { ksKeyVel_.store(velocity); ksKeysMask_.fetch_or(1u << key); }
  else ksKeysMask_.fetch_and(~(1u << key));
}

void MonzaProcessor::handleMidi(const juce::MidiMessage& m) {
  if (ksMidiOn_) {                      // the notes play the KS keys (and can be recorded by the sequencer)
    const int k = m.getNoteNumber() - ksBaseNote_;
    if (m.isNoteOn()) { if (k >= 0 && k < 30) engine_.ksKeyDown(k, m.getFloatVelocity()); }
    else if (m.isNoteOff()) { if (k >= 0 && k < 30) engine_.ksKeyUp(k); }
    else if (m.isAllNotesOff() || m.isAllSoundOff()) { for (int i = 0; i < 30; ++i) engine_.ksKeyUp(i); }
    return;
  }
  auto drop = [this](int note) {
    int k = 0;
    for (int i = 0; i < heldCount_; ++i) if (held_[static_cast<size_t>(i)] != note) held_[static_cast<size_t>(k++)] = held_[static_cast<size_t>(i)];
    heldCount_ = k;
  };
  if (m.isNoteOn()) {
    drop(m.getNoteNumber());
    if (heldCount_ < static_cast<int>(held_.size())) held_[static_cast<size_t>(heldCount_++)] = m.getNoteNumber();
    engine_.setMidiNote(m.getNoteNumber());
    engine_.setExternalGate(true);
  } else if (m.isNoteOff()) {
    drop(m.getNoteNumber());
    if (heldCount_ > 0) engine_.setMidiNote(held_[static_cast<size_t>(heldCount_ - 1)]);   // back to the previous held note
    else engine_.setExternalGate(false);
  } else if (m.isAllNotesOff() || m.isAllSoundOff()) {
    heldCount_ = 0;
    engine_.setExternalGate(false);
  }
}

void MonzaProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals noDenormals;
  const uint32_t v = pinsVersion_.load(std::memory_order_acquire);
  if (v != appliedVersion_) {
    for (int r = 0; r < 16; ++r)
      for (int c = 0; c < 16; ++c)
        engine_.setPin(r, c, static_cast<monza::PinType>(pins_[r * 16 + c].load(std::memory_order_relaxed)));
    appliedVersion_ = v;
  }
  const uint64_t seed = seed_.load();
  if (seed != appliedSeed_) { engine_.setToleranceSeed(seed); appliedSeed_ = seed; }
  auto params = readParams();
  // KS clock: the knob (exponential, 1.2 s at 0 down to 20 ms at 10) or the host tempo.
  params.ksClockSeconds = static_cast<float>(1.2 * std::pow(0.02 / 1.2, value(apvts, "ks_clock") / 10.0));
  bool hostBarCrossing = false;
  hostPlaying_ = false;
  if (value(apvts, "ks_sync") > 0.5f) {
    if (auto* ph = getPlayHead())
      if (auto pos = ph->getPosition())
        if (auto bpm = pos->getBpm())
          if (*bpm > 20.0) {
            hostPlaying_ = pos->getIsPlaying();
            if (hostPlaying_)
              if (auto ppq = pos->getPpqPosition()) {
                const auto ts = pos->getTimeSignature();
                const double beatsPerBar = ts ? ts->numerator * 4.0 / std::max(1, ts->denominator) : 4.0;
                const double end = *ppq + buffer.getNumSamples() / getSampleRate() * *bpm / 60.0;
                hostBarCrossing = std::floor(*ppq / beatsPerBar) != std::floor(end / beatsPerBar);
              }
            static const double stepsPerBeat[4] = {1.0, 2.0, 4.0, 8.0};
            params.ksClockSeconds = static_cast<float>(60.0 / (*bpm * stepsPerBeat[std::clamp(static_cast<int>(value(apvts, "ks_div")), 0, 3)]));
          }
  }
  engine_.setParams(params);
  ksMidiOn_ = value(apvts, "ks_midi") > 0.5f;
  ksBaseNote_ = params.ksBaseNote;
  {
    // Pads act on the rising edge; the on-screen keyboard and the Random pad are levels.
    const bool rec = value(apvts, "ks_record") > 0.5f, play = value(apvts, "ks_play") > 0.5f, stop = value(apvts, "ks_stop") > 0.5f;
    uint32_t clear = 0;
    if (rec && !prevRecord_) { engine_.ksRecord(); clear |= 1u; }
    if (play && !prevPlay_) {
      // "Play at bar": wait for the next bar line of the host (block accuracy, far below one step); without a running host it starts at once.
      if (value(apvts, "ks_sync") > 1.5f && hostPlaying_) pendingPlay_ = true; else engine_.ksPlay();
      clear |= 2u;
    }
    if (stop && !prevStop_) { pendingPlay_ = false; engine_.ksStop(); clear |= 4u; }
    if (pendingPlay_ && hostBarCrossing) { pendingPlay_ = false; engine_.ksPlay(); }
    if (clear) padClear_.fetch_or(clear);
    prevRecord_ = rec; prevPlay_ = play; prevStop_ = stop;
    engine_.ksRandom(value(apvts, "ks_random") > 0.5f);
    const uint32_t mask = ksKeysMask_.load();
    const uint32_t diff = mask ^ ksKeysApplied_;
    for (int k = 0; k < 30; ++k)
      if (diff & (1u << k)) { if (mask & (1u << k)) engine_.ksKeyDown(k, ksKeyVel_.load()); else engine_.ksKeyUp(k); }
    ksKeysApplied_ = mask;
  }

  const int n = buffer.getNumSamples();
  if (scratch_.empty()) { buffer.clear(); return; }
  auto in = getBusBuffer(buffer, true, 0);
  const float* inL = in.getNumChannels() > 0 ? in.getReadPointer(0) : nullptr;
  const float* inR = in.getNumChannels() > 1 ? in.getReadPointer(1) : inL;
  auto out = getBusBuffer(buffer, false, 0);
  float* outL = out.getWritePointer(0);
  float* outR = out.getNumChannels() > 1 ? out.getWritePointer(1) : nullptr;
  // Process in chunks through preallocated scratch (input and output may share memory).
  const int chunk = scratchBlock_;
  float* sL = scratch_.data();
  float* sR = sL + chunk;
  float* sOut = sR + chunk;
  auto ev = midi.begin();
  for (int done = 0; done < n;) {
    // MIDI: apply the events due now, and cut the chunk at the next one (sample-accurate).
    while (ev != midi.end() && (*ev).samplePosition <= done) { handleMidi((*ev).getMessage()); ++ev; }
    int m = std::min(chunk, n - done);
    if (ev != midi.end()) m = std::min(m, std::max(1, (*ev).samplePosition - done));
    if (inL != nullptr) {
      std::copy(inL + done, inL + done + m, sL);
      std::copy(inR + done, inR + done + m, sR);
    }
    engine_.process(inL ? sL : nullptr, inL ? sR : nullptr, outL + done, outR ? outR + done : sOut, m);
    done += m;
  }
  midi.clear();   // this plugin does not produce MIDI
  for (int ch = out.getNumChannels(); ch < buffer.getNumChannels(); ++ch) buffer.clear(ch, 0, n);
  meter_.store(engine_.meterNeedle());
  ksPos_.store(engine_.keySequencer().position());
  ksMode_.store(static_cast<int>(engine_.keySequencer().mode()));
}

monza::PinType MonzaProcessor::getPin(int r, int c) const {
  return static_cast<monza::PinType>(pins_[r * 16 + c].load());
}

void MonzaProcessor::setPin(int r, int c, monza::PinType t) {
  pins_[r * 16 + c].store(static_cast<uint8_t>(t));
  pinsVersion_.fetch_add(1, std::memory_order_release);
}

juce::String MonzaProcessor::matrixToString() const {
  juce::String s;
  static const char codes[4] = {'.', 'w', 'r', 'g'};
  for (auto& p : pins_) s << codes[p.load() & 3];
  return s;
}

void MonzaProcessor::matrixFromString(const juce::String& s) {
  for (int i = 0; i < 256; ++i) {
    const juce::juce_wchar ch = i < s.length() ? s[i] : '.';
    uint8_t t = 0;
    if (ch == 'w') t = 1;
    else if (ch == 'r') t = 2;
    else if (ch == 'g') t = 3;
    pins_[i].store(t);
  }
  pinsVersion_.fetch_add(1);
}

void MonzaProcessor::getStateInformation(juce::MemoryBlock& dest) {
  auto state = apvts.copyState();
  state.setProperty("matrix", matrixToString(), nullptr);
  state.setProperty("seed", juce::String(static_cast<juce::int64>(seed_.load())), nullptr);
  if (auto xml = state.createXml()) copyXmlToBinary(*xml, dest);
}

void MonzaProcessor::setStateInformation(const void* data, int size) {
  if (auto xml = getXmlFromBinary(data, size)) {
    if (!xml->hasTagName(apvts.state.getType())) return;
    auto tree = juce::ValueTree::fromXml(*xml);
    matrixFromString(tree.getProperty("matrix", "").toString());
    seed_.store(static_cast<uint64_t>(tree.getProperty("seed", "1").toString().getLargeIntValue()));
    apvts.replaceState(tree);
  }
}

juce::AudioProcessorEditor* MonzaProcessor::createEditor() {
#if defined(MONZA_PANEL_VCS3)
  return new Vcs3Editor(*this);
#elif defined(MONZA_PANEL_AKS)
  return new AksEditor(*this);
#else
  return new MatrixEditor(*this);
#endif
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MonzaProcessor(); }
