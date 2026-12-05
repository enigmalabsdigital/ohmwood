#include "Parameters.h"

namespace ohm::param {

using APF = juce::AudioParameterFloat;
using APC = juce::AudioParameterChoice;
using APB = juce::AudioParameterBool;
using API = juce::AudioParameterInt;
using Range = juce::NormalisableRange<float>;

namespace {

Range skewed(float lo, float hi, float centre) {
    Range r(lo, hi);
    r.setSkewForCentre(centre);
    return r;
}

juce::String fmtTime(float s, int) {
    return s < 1.0f ? juce::String(juce::roundToInt(s * 1000.0f)) + " ms" : juce::String(s, 2) + " s";
}
juce::String fmtHz(float hz, int) {
    return hz < 1000.0f ? juce::String(hz, hz < 10.0f ? 2 : 0) + " Hz" : juce::String(hz / 1000.0f, 2) + " kHz";
}
juce::String fmtPct(float v, int) { return juce::String(juce::roundToInt(v * 100.0f)) + "%"; }
juce::String fmtSemi(float v, int) { return (v > 0 ? "+" : "") + juce::String(v, 2) + " st"; }
juce::String fmtDb(float v, int) { return v <= -47.9f ? juce::String("-inf dB") : juce::String(v, 1) + " dB"; }

std::unique_ptr<APF> pct(const char* id, const juce::String& name, float def) {
    return std::make_unique<APF>(juce::ParameterID{id, 1}, name, Range(0.0f, 1.0f), def,
                                 juce::AudioParameterFloatAttributes().withStringFromValueFunction(fmtPct));
}
std::unique_ptr<APF> time(const char* id, const juce::String& name, float def) {
    return std::make_unique<APF>(juce::ParameterID{id, 1}, name, skewed(0.001f, 10.0f, 0.3f), def,
                                 juce::AudioParameterFloatAttributes().withStringFromValueFunction(fmtTime));
}

} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const juce::StringArray ranges{"32'", "16'", "8'", "4'", "2'"};
    const juce::StringArray waves{"Triangle", "Tri-Saw", "Saw", "Square", "Wide Pulse", "Narrow Pulse"};

    for (int i = 0; i < 3; ++i) {
        const juce::String n = "Osc " + juce::String(i + 1) + " ";
        layout.add(std::make_unique<APC>(juce::ParameterID{oscRange[i], 1}, n + "Range", ranges, 2));
        layout.add(std::make_unique<APC>(juce::ParameterID{oscWave[i], 1}, n + "Wave", waves, 2));
        layout.add(std::make_unique<APF>(juce::ParameterID{oscDetune[i], 1}, n + "Detune", Range(-7.0f, 7.0f), 0.0f,
                                         juce::AudioParameterFloatAttributes().withStringFromValueFunction(fmtSemi)));
        layout.add(pct(oscLevel[i], n + "Level", i == 0 ? 1.0f : 0.0f));
    }
    layout.add(pct(noiseLevel, "Noise Level", 0.0f));
    layout.add(std::make_unique<APC>(juce::ParameterID{noiseColor, 1}, "Noise Color", juce::StringArray{"White", "Pink"}, 0));

    layout.add(std::make_unique<APF>(juce::ParameterID{cutoff, 1}, "Cutoff", skewed(20.0f, 20000.0f, 1000.0f), 4000.0f,
                                     juce::AudioParameterFloatAttributes().withStringFromValueFunction(fmtHz)));
    layout.add(pct(resonance, "Resonance", 0.2f));
    layout.add(pct(drive, "Drive", 0.2f));
    layout.add(pct(filterEnvAmount, "Filter Env Amount", 0.4f));
    layout.add(pct(keyTrack, "Key Tracking", 0.5f));
    layout.add(pct(filterVelocity, "Filter Velocity", 0.3f));

    layout.add(time(fAttack, "Filter Attack", 0.005f));
    layout.add(time(fDecay, "Filter Decay", 0.6f));
    layout.add(pct(fSustain, "Filter Sustain", 0.3f));
    layout.add(time(fRelease, "Filter Release", 0.4f));
    layout.add(time(aAttack, "Amp Attack", 0.005f));
    layout.add(time(aDecay, "Amp Decay", 0.5f));
    layout.add(pct(aSustain, "Amp Sustain", 0.8f));
    layout.add(time(aRelease, "Amp Release", 0.3f));
    layout.add(pct(ampVelocity, "Amp Velocity", 0.5f));

    layout.add(pct(modMix, "Mod Mix (Osc 3 / Noise)", 0.0f));
    layout.add(pct(modAmount, "Mod Amount", 0.0f));
    layout.add(std::make_unique<APB>(juce::ParameterID{modPitch, 1}, "Mod to Pitch", false));
    layout.add(std::make_unique<APB>(juce::ParameterID{modFilter, 1}, "Mod to Filter", false));
    layout.add(std::make_unique<APB>(juce::ParameterID{osc3Lfo, 1}, "Osc 3 LFO Mode", false));
    layout.add(std::make_unique<APF>(juce::ParameterID{lfoRate, 1}, "LFO Rate", skewed(0.05f, 30.0f, 3.0f), 5.0f,
                                     juce::AudioParameterFloatAttributes().withStringFromValueFunction(fmtHz)));

    layout.add(std::make_unique<APF>(juce::ParameterID{glide, 1}, "Glide", skewed(0.0f, 2.0f, 0.2f), 0.0f,
                                     juce::AudioParameterFloatAttributes().withStringFromValueFunction(fmtTime)));
    layout.add(std::make_unique<API>(juce::ParameterID{voices, 1}, "Voices", 1, 16, 8));
    layout.add(std::make_unique<APC>(juce::ParameterID{mode, 1}, "Mode", juce::StringArray{"Poly", "Mono", "Unison"}, 0));
    layout.add(pct(unisonDetune, "Unison Detune", 0.3f));
    layout.add(pct(drift, "Drift", 0.2f));
    layout.add(std::make_unique<API>(juce::ParameterID{bendRange, 1}, "Bend Range", 1, 12, 2));
    layout.add(std::make_unique<APF>(juce::ParameterID{tune, 1}, "Tune", Range(-1.0f, 1.0f), 0.0f,
                                     juce::AudioParameterFloatAttributes().withStringFromValueFunction(fmtSemi)));
    layout.add(std::make_unique<APF>(juce::ParameterID{master, 1}, "Master", Range(-48.0f, 6.0f), -6.0f,
                                     juce::AudioParameterFloatAttributes().withStringFromValueFunction(fmtDb)));
    return layout;
}

Reader::Reader(juce::AudioProcessorValueTreeState& state) : s(state) {
    for (int i = 0; i < 3; ++i) {
        range[i] = get(oscRange[i]);
        wave[i] = get(oscWave[i]);
        det[i] = get(oscDetune[i]);
        lvl[i] = get(oscLevel[i]);
    }
    noiseLvl = get(noiseLevel); noiseCol = get(noiseColor);
    cut = get(cutoff); res = get(resonance); drv = get(drive); envAmt = get(filterEnvAmount);
    key = get(keyTrack); fVel = get(filterVelocity);
    fa = get(fAttack); fd = get(fDecay); fs = get(fSustain); fr = get(fRelease);
    aa = get(aAttack); ad = get(aDecay); as = get(aSustain); ar = get(aRelease); aVel = get(ampVelocity);
    mMix = get(modMix); mAmt = get(modAmount); mPitch = get(modPitch); mFilter = get(modFilter);
    lfoMode = get(osc3Lfo); lfo = get(lfoRate);
    gl = get(glide); vox = get(voices); md = get(mode); uni = get(unisonDetune); dr = get(drift);
    bend = get(bendRange); tn = get(tune); mst = get(master);
}

std::atomic<float>* Reader::get(const char* id) const {
    auto* p = s.getRawParameterValue(id);
    jassert(p != nullptr);
    return p;
}

EngineParams Reader::read() const {
    EngineParams p;
    for (int i = 0; i < 3; ++i) {
        p.osc[i].octave = juce::roundToInt(range[i]->load()) - 2;
        p.osc[i].wave = static_cast<Wave>(juce::roundToInt(wave[i]->load()));
        p.osc[i].detune = det[i]->load();
        p.osc[i].level = lvl[i]->load();
    }
    p.noiseLevel = noiseLvl->load();
    p.noisePink = noiseCol->load() > 0.5f;
    p.cutoff = cut->load();
    p.resonance = res->load();
    p.drive = drv->load();
    p.filterEnvAmount = envAmt->load();
    p.keyTrack = key->load();
    p.filterVelocity = fVel->load();
    p.fA = fa->load(); p.fD = fd->load(); p.fS = fs->load(); p.fR = fr->load();
    p.aA = aa->load(); p.aD = ad->load(); p.aS = as->load(); p.aR = ar->load();
    p.ampVelocity = aVel->load();
    p.modMix = mMix->load();
    p.modAmount = mAmt->load();
    p.modPitch = mPitch->load() > 0.5f;
    p.modFilter = mFilter->load() > 0.5f;
    p.osc3Lfo = lfoMode->load() > 0.5f;
    p.lfoRate = lfo->load();
    p.glide = gl->load();
    p.voices = juce::roundToInt(vox->load());
    p.mode = static_cast<Mode>(juce::roundToInt(md->load()));
    p.unisonDetune = uni->load();
    p.drift = dr->load();
    p.bendRange = bend->load();
    p.tune = tn->load();
    p.masterGain = mst->load() <= -47.9f ? 0.0f : juce::Decibels::decibelsToGain(mst->load());
    return p;
}

} // namespace ohm::param
