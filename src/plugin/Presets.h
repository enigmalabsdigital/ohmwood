#pragma once
// Factory presets. Each lists only what differs from the defaults (plain values:
// seconds, Hz, 0..1, choice index, 0/1 for switches). Range index: 0=32' 1=16' 2=8' 3=4' 4=2'.
// Wave index: 0=Triangle 1=Tri-Saw 2=Saw 3=Square 4=Wide Pulse 5=Narrow Pulse.
// LFO shape: 0=Sine 1=Triangle 2=Saw Up 3=Saw Down 4=Square 5=S&H.
// Division: 0=4 bars 1=2 bars 2=1/1 3=1/2 4=1/2. 5=1/4 6=1/4. 7=1/4T 8=1/8 9=1/8. 10=1/8T 11=1/16 12=1/16T 13=1/32.

#include <juce_audio_processors/juce_audio_processors.h>
#include <utility>
#include <vector>

namespace ohm {

struct FactoryPreset {
    const char* category;   // heading in the preset menu
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

const std::vector<FactoryPreset>& factoryPresets();

// Resets every parameter to its default, then applies the preset's values.
void applyFactoryPreset(juce::AudioProcessorValueTreeState& state, const FactoryPreset& preset);

} // namespace ohm
