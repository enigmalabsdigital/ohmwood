#pragma once

#include "../dsp/Engine.h"
#include "Parameters.h"
#include <juce_audio_utils/juce_audio_utils.h>

class OhmwoodProcessor : public juce::AudioProcessor {
public:
    OhmwoodProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; } // delay and reverb tails

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboardState;
    juce::String presetName { "Init" };   // shown in the editor; saved with the state
    float uiScale = 1.0f;                 // editor window size, saved with the state

private:
    void handleMidi(const juce::MidiMessage& m);

    ohm::Engine engine;
    ohm::param::Reader reader;
    juce::AudioBuffer<float> scratch;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OhmwoodProcessor)
};
