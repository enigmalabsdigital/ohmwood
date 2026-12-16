#pragma once
// Everything the engine needs from the parameter set, as plain values.

#include "Lfo.h"
#include "Oscillator.h"

namespace ohm {

enum class Mode { Poly = 0, Mono = 1, Unison = 2 };

struct OscParams {
    int octave = 0;            // -2 (32') .. +2 (2'), 0 = 8'
    Wave wave = Wave::Saw;
    float detune = 0.0f;       // semitones
    float level = 0.0f;        // 0..1
};

struct EngineParams {
    OscParams osc[3] = {{0, Wave::Saw, 0.0f, 1.0f}, {0, Wave::Saw, 0.0f, 0.0f}, {0, Wave::Saw, 0.0f, 0.0f}};
    float noiseLevel = 0.0f;
    bool noisePink = false;

    float cutoff = 4000.0f;    // Hz
    float resonance = 0.2f;    // 0..1
    float drive = 0.2f;        // 0..1
    float filterEnvAmount = 0.4f; // 0..1, up to 6 octaves
    float keyTrack = 0.5f;     // 0..1
    float filterVelocity = 0.3f;

    float fA = 0.005f, fD = 0.6f, fS = 0.3f, fR = 0.4f;
    float aA = 0.005f, aD = 0.5f, aS = 0.8f, aR = 0.3f;
    float ampVelocity = 0.5f;

    float modMix = 0.0f;       // 0 = oscillator 3, 1 = noise
    float modAmount = 0.0f;    // added to the mod wheel
    bool modPitch = false;
    bool modFilter = false;
    bool osc3Lfo = false;      // oscillator 3 runs at lfoRate, not from the keyboard
    float lfoRate = 5.0f;      // Hz

    float glide = 0.0f;        // seconds
    int voices = 8;
    Mode mode = Mode::Poly;
    float unisonDetune = 0.3f; // 0..1
    float drift = 0.2f;        // 0..1
    float bendRange = 2.0f;    // semitones
    float tune = 0.0f;         // semitones
    float masterGain = 0.5f;   // linear

    // LFO (shared by all voices)
    LfoShape lfoShape = LfoShape::Sine;
    float lfo2Rate = 5.0f;     // Hz, when not synced
    bool lfoSync = false;
    int lfoDivision = 8;       // index into kDivisionNames
    float lfoPitch = 0.0f;     // 0..1 (squared, up to 12 semitones)
    float lfoFilter = 0.0f;    // 0..1 (up to 4 octaves)
    float lfoAmp = 0.0f;       // 0..1 tremolo depth
    float lfoFade = 0.0f;      // seconds for the LFO to fade in after each note

    // Effects
    float chorusMix = 0.0f, chorusRate = 0.6f, chorusDepth = 0.5f;
    float delayMix = 0.0f, delayTime = 0.375f; // seconds, when not synced
    bool delaySync = true;
    int delayDivision = 9;     // 1/8 dotted
    float delayFeedback = 0.35f, delayTone = 0.6f;
    bool delayPingPong = true;
    float reverbMix = 0.0f, reverbSize = 0.5f, reverbDamp = 0.4f;
};

} // namespace ohm
