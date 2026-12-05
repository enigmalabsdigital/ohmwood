#include "Presets.h"

namespace ohm {

const std::vector<FactoryPreset>& factoryPresets() {
    static const std::vector<FactoryPreset> presets = {
        {"Init", {}},
        {"Classic Bass",
         {{"osc1Range", 1}, {"osc2Range", 1}, {"osc2Level", 0.8f}, {"osc2Detune", 0.08f}, {"osc3Range", 0},
          {"osc3Wave", 3}, {"osc3Level", 0.5f}, {"cutoff", 320}, {"resonance", 0.35f}, {"drive", 0.45f},
          {"filterEnvAmount", 0.55f}, {"fDecay", 0.28f}, {"fSustain", 0.1f}, {"aDecay", 0.4f}, {"aSustain", 0.9f},
          {"aRelease", 0.08f}, {"mode", 1}, {"glide", 0.03f}}},
        {"Fat Lead",
         {{"osc2Level", 0.9f}, {"osc2Detune", 0.12f}, {"osc3Level", 0.8f}, {"osc3Detune", -0.1f}, {"osc3Range", 1},
          {"cutoff", 1400}, {"resonance", 0.3f}, {"drive", 0.5f}, {"filterEnvAmount", 0.45f}, {"fDecay", 0.5f},
          {"fSustain", 0.45f}, {"mode", 1}, {"glide", 0.08f}}},
        {"Brass Section",
         {{"osc2Level", 0.85f}, {"osc2Detune", 0.07f}, {"cutoff", 700}, {"resonance", 0.1f},
          {"filterEnvAmount", 0.6f}, {"fAttack", 0.08f}, {"fDecay", 0.9f}, {"fSustain", 0.45f},
          {"aAttack", 0.03f}, {"aSustain", 0.9f}, {"aRelease", 0.35f}, {"filterVelocity", 0.5f}, {"drift", 0.4f}}},
        {"Warm Strings",
         {{"osc1Wave", 1}, {"osc2Wave", 1}, {"osc2Level", 0.9f}, {"osc2Detune", 0.1f}, {"osc3Wave", 2},
          {"osc3Range", 3}, {"osc3Level", 0.4f}, {"osc3Detune", -0.08f}, {"cutoff", 2600}, {"resonance", 0.05f},
          {"filterEnvAmount", 0.15f}, {"aAttack", 0.6f}, {"aDecay", 1.0f}, {"aSustain", 0.85f}, {"aRelease", 1.4f},
          {"fAttack", 0.7f}, {"drift", 0.5f}, {"master", -8}}},
        {"Soft Pad",
         {{"osc1Wave", 0}, {"osc2Wave", 4}, {"osc2Level", 0.6f}, {"osc2Detune", 0.05f}, {"noiseLevel", 0.08f},
          {"noiseColor", 1}, {"cutoff", 1200}, {"resonance", 0.25f}, {"filterEnvAmount", 0.25f},
          {"fAttack", 1.6f}, {"fDecay", 2.5f}, {"fSustain", 0.5f}, {"fRelease", 2.0f}, {"aAttack", 1.2f},
          {"aSustain", 1.0f}, {"aRelease", 2.5f}, {"drift", 0.6f}, {"master", -8}}},
        {"Poly Pluck",
         {{"osc1Wave", 3}, {"osc2Wave", 2}, {"osc2Level", 0.6f}, {"osc2Range", 3}, {"cutoff", 300},
          {"resonance", 0.45f}, {"filterEnvAmount", 0.7f}, {"fDecay", 0.22f}, {"fSustain", 0.0f},
          {"aDecay", 0.45f}, {"aSustain", 0.0f}, {"aRelease", 0.4f}, {"filterVelocity", 0.6f}}},
        {"Resonant Sweep",
         {{"osc2Level", 0.7f}, {"osc2Detune", -0.1f}, {"cutoff", 180}, {"resonance", 0.85f},
          {"filterEnvAmount", 0.75f}, {"fAttack", 1.2f}, {"fDecay", 2.5f}, {"fSustain", 0.2f}, {"fRelease", 1.5f},
          {"aRelease", 1.0f}}},
        {"Wobble Bass",
         {{"osc1Range", 1}, {"osc2Range", 1}, {"osc2Wave", 3}, {"osc2Level", 0.8f}, {"cutoff", 260},
          {"resonance", 0.55f}, {"drive", 0.6f}, {"filterEnvAmount", 0.1f}, {"osc3Lfo", 1}, {"lfoRate", 3.0f},
          {"osc3Wave", 0}, {"modFilter", 1}, {"modAmount", 0.7f}, {"mode", 1}, {"glide", 0.05f}}},
        {"Vibrato Lead",
         {{"osc1Wave", 4}, {"osc2Wave", 2}, {"osc2Level", 0.7f}, {"osc2Range", 3}, {"cutoff", 2200},
          {"resonance", 0.3f}, {"filterEnvAmount", 0.3f}, {"osc3Lfo", 1}, {"lfoRate", 5.5f}, {"osc3Wave", 0},
          {"modPitch", 1}, {"modAmount", 0.18f}, {"mode", 1}, {"glide", 0.12f}}},
        {"Unison Monster",
         {{"osc2Level", 0.9f}, {"osc2Detune", 0.07f}, {"osc3Level", 0.7f}, {"osc3Range", 1}, {"cutoff", 900},
          {"resonance", 0.4f}, {"drive", 0.7f}, {"filterEnvAmount", 0.5f}, {"fDecay", 0.7f}, {"fSustain", 0.35f},
          {"mode", 2}, {"voices", 6}, {"unisonDetune", 0.45f}, {"glide", 0.06f}, {"master", -10}}},
    };
    return presets;
}

void applyFactoryPreset(juce::AudioProcessorValueTreeState& state, const FactoryPreset& preset) {
    for (auto* p : state.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(p))
            rp->setValueNotifyingHost(rp->getDefaultValue());
    for (const auto& [id, value] : preset.values)
        if (auto* rp = state.getParameter(id))
            rp->setValueNotifyingHost(rp->convertTo0to1(value));
        else
            jassertfalse; // unknown parameter id in a preset
}

} // namespace ohm
