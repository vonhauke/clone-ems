#include "PluginProcessor.h"
#include "monza/version.h"

MonzaProcessor::MonzaProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                         // Sidechain-style input: carries the "external inputs" of the
                         // original if the host routes audio to an instrument plugin.
                         .withInput("Sidechain", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout MonzaProcessor::createLayout() {
  juce::AudioProcessorValueTreeState::ParameterLayout l;
  // Stage 1 placeholder; the real knobs (0-10 like the panel) arrive in later stages.
  l.add(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID{"tolerance", 1}, "Component tolerance",
      juce::NormalisableRange<float>(0.0f, 100.0f), 0.0f));
  return l;
}

const juce::String MonzaProcessor::getName() const {
#if defined(MONZA_PANEL_AKS)
  return "Monza AKS";
#else
  return "Monza VCS3";
#endif
}

void MonzaProcessor::prepareToPlay(double, int) {}

bool MonzaProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
  if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
  const auto in = l.getChannelSet(true, 0);
  return in.isDisabled() || in == juce::AudioChannelSet::stereo() ||
         in == juce::AudioChannelSet::mono();
}

void MonzaProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals noDenormals;
  midi.clear();      // stage 1: MIDI is accepted but not used yet
  buffer.clear();    // stage 1: silent plugin
}

juce::AudioProcessorEditor* MonzaProcessor::createEditor() {
  return new juce::GenericAudioProcessorEditor(*this);
}

void MonzaProcessor::getStateInformation(juce::MemoryBlock& dest) {
  if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest);
}

void MonzaProcessor::setStateInformation(const void* data, int size) {
  if (auto xml = getXmlFromBinary(data, size))
    if (xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MonzaProcessor(); }
