#pragma once

#include "../dsp/Params.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace ohm::param {

// Parameter IDs (also the keys used by presets and saved state).
inline const char* oscRange[3] = {"osc1Range", "osc2Range", "osc3Range"};
inline const char* oscWave[3] = {"osc1Wave", "osc2Wave", "osc3Wave"};
inline const char* oscDetune[3] = {"osc1Detune", "osc2Detune", "osc3Detune"};
inline const char* oscLevel[3] = {"osc1Level", "osc2Level", "osc3Level"};
inline constexpr const char* noiseLevel = "noiseLevel";
inline constexpr const char* noiseColor = "noiseColor";
inline constexpr const char* cutoff = "cutoff";
inline constexpr const char* resonance = "resonance";
inline constexpr const char* drive = "drive";
inline constexpr const char* filterEnvAmount = "filterEnvAmount";
inline constexpr const char* keyTrack = "keyTrack";
inline constexpr const char* filterVelocity = "filterVelocity";
inline constexpr const char* fAttack = "fAttack";
inline constexpr const char* fDecay = "fDecay";
inline constexpr const char* fSustain = "fSustain";
inline constexpr const char* fRelease = "fRelease";
inline constexpr const char* aAttack = "aAttack";
inline constexpr const char* aDecay = "aDecay";
inline constexpr const char* aSustain = "aSustain";
inline constexpr const char* aRelease = "aRelease";
inline constexpr const char* ampVelocity = "ampVelocity";
inline constexpr const char* modMix = "modMix";
inline constexpr const char* modAmount = "modAmount";
inline constexpr const char* modPitch = "modPitch";
inline constexpr const char* modFilter = "modFilter";
inline constexpr const char* osc3Lfo = "osc3Lfo";
inline constexpr const char* lfoRate = "lfoRate";
inline constexpr const char* glide = "glide";
inline constexpr const char* voices = "voices";
inline constexpr const char* mode = "mode";
inline constexpr const char* unisonDetune = "unisonDetune";
inline constexpr const char* drift = "drift";
inline constexpr const char* bendRange = "bendRange";
inline constexpr const char* tune = "tune";
inline constexpr const char* master = "master";
inline constexpr const char* lfoShape = "lfoShape";
inline constexpr const char* lfo2Rate = "lfo2Rate";
inline constexpr const char* lfoSync = "lfoSync";
inline constexpr const char* lfoDivision = "lfoDivision";
inline constexpr const char* lfoPitch = "lfoPitch";
inline constexpr const char* lfoFilter = "lfoFilter";
inline constexpr const char* lfoAmp = "lfoAmp";
inline constexpr const char* lfoFade = "lfoFade";
inline constexpr const char* chorusMix = "chorusMix";
inline constexpr const char* chorusRate = "chorusRate";
inline constexpr const char* chorusDepth = "chorusDepth";
inline constexpr const char* delayMix = "delayMix";
inline constexpr const char* delayTime = "delayTime";
inline constexpr const char* delaySync = "delaySync";
inline constexpr const char* delayDivision = "delayDivision";
inline constexpr const char* delayFeedback = "delayFeedback";
inline constexpr const char* delayTone = "delayTone";
inline constexpr const char* delayPingPong = "delayPingPong";
inline constexpr const char* reverbMix = "reverbMix";
inline constexpr const char* reverbSize = "reverbSize";
inline constexpr const char* reverbDamp = "reverbDamp";

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

// Reads the current parameter values into the engine's plain struct (audio thread safe).
class Reader {
public:
    explicit Reader(juce::AudioProcessorValueTreeState& state);
    EngineParams read() const;

private:
    std::atomic<float>* get(const char* id) const;
    juce::AudioProcessorValueTreeState& s;
    std::atomic<float> *range[3], *wave[3], *det[3], *lvl[3];
    std::atomic<float> *noiseLvl, *noiseCol, *cut, *res, *drv, *envAmt, *key, *fVel, *fa, *fd, *fs, *fr,
        *aa, *ad, *as, *ar, *aVel, *mMix, *mAmt, *mPitch, *mFilter, *lfoMode, *lfo, *gl, *vox, *md, *uni, *dr,
        *bend, *tn, *mst;
    std::atomic<float> *lShape, *lRate, *lSync, *lDiv, *lPitch, *lFilter, *lAmp, *lFade, *chMix, *chRate, *chDepth,
        *dMix, *dTime, *dSync, *dDiv, *dFb, *dTone, *dPing, *rvMix, *rvSize, *rvDamp;
};

} // namespace ohm::param
