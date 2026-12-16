#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

OhmwoodProcessor::OhmwoodProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "OhmwoodState", ohm::param::createLayout()),
      reader(state) {}

void OhmwoodProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    engine.prepare(sampleRate, samplesPerBlock);
    engine.setParams(reader.read());
    scratch.setSize(2, samplesPerBlock);
    keyboardState.reset();
}

bool OhmwoodProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void OhmwoodProcessor::handleMidi(const juce::MidiMessage& m) {
    if (m.isNoteOn())
        engine.noteOn(m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())
        engine.noteOff(m.getNoteNumber());
    else if (m.isPitchWheel())
        engine.setPitchBend((m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isSustainPedalOn())
        engine.setSustain(true);
    else if (m.isSustainPedalOff())
        engine.setSustain(false);
    else if (m.isController() && m.getControllerNumber() == 1)
        engine.setModWheel(m.getControllerValue() / 127.0f);
    else if (m.isAllNotesOff() || m.isAllSoundOff())
        engine.allNotesOff();
}

void OhmwoodProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer(midi, 0, n, true);
    engine.setParams(reader.read());
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) engine.setTempo(*bpm);

    if (scratch.getNumSamples() < n) scratch.setSize(2, n, false, false, true); // host sent a bigger block
    float* L = scratch.getWritePointer(0);
    float* R = scratch.getWritePointer(1);

    int pos = 0;
    for (const auto meta : midi) {
        const int t = juce::jlimit(0, n, meta.samplePosition);
        if (t > pos) { engine.render(L + pos, R + pos, t - pos); pos = t; }
        handleMidi(meta.getMessage());
    }
    if (pos < n) engine.render(L + pos, R + pos, n - pos);

    if (buffer.getNumChannels() >= 2) {
        buffer.copyFrom(0, 0, L, n);
        buffer.copyFrom(1, 0, R, n);
    } else if (buffer.getNumChannels() == 1) {
        buffer.copyFrom(0, 0, L, n, 0.5f);
        buffer.addFrom(0, 0, R, n, 0.5f);
    }
}

int OhmwoodProcessor::getNumPrograms() { return static_cast<int>(ohm::factoryPresets().size()); }

void OhmwoodProcessor::setCurrentProgram(int index) {
    const auto& presets = ohm::factoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size())) return;
    currentProgram = index;
    presetName = presets[static_cast<size_t>(index)].name;
    ohm::applyFactoryPreset(state, presets[static_cast<size_t>(index)]);
}

const juce::String OhmwoodProcessor::getProgramName(int index) {
    const auto& presets = ohm::factoryPresets();
    return index >= 0 && index < static_cast<int>(presets.size()) ? presets[static_cast<size_t>(index)].name : "";
}

void OhmwoodProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto s = state.copyState();
    s.setProperty("presetName", presetName, nullptr);
    s.setProperty("uiScale", uiScale, nullptr);
    if (auto xml = s.createXml()) copyXmlToBinary(*xml, destData);
}

void OhmwoodProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(state.state.getType())) {
            auto s = juce::ValueTree::fromXml(*xml);
            presetName = s.getProperty("presetName", "Init").toString();
            uiScale = static_cast<float>(s.getProperty("uiScale", 1.0));
            state.replaceState(s);
        }
}

juce::AudioProcessorEditor* OhmwoodProcessor::createEditor() { return new OhmwoodEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OhmwoodProcessor(); }
