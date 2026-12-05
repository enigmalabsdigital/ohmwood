#pragma once
// Factory presets. Each lists only what differs from the defaults (plain values:
// seconds, Hz, 0..1, choice index, 0/1 for switches). Range index: 0=32' 1=16' 2=8' 3=4' 4=2'.
// Wave index: 0=Triangle 1=Tri-Saw 2=Saw 3=Square 4=Wide Pulse 5=Narrow Pulse.

#include <juce_audio_processors/juce_audio_processors.h>
#include <utility>
#include <vector>

namespace ohm {

struct FactoryPreset {
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

const std::vector<FactoryPreset>& factoryPresets();

// Resets every parameter to its default, then applies the preset's values.
void applyFactoryPreset(juce::AudioProcessorValueTreeState& state, const FactoryPreset& preset);

} // namespace ohm
