#pragma once
// Everything the engine needs from the parameter set, as plain values.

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
};

} // namespace ohm
