#pragma once
// Four-pole transistor-ladder style low-pass filter.
// Zero-delay-feedback (TPT) one-pole stages with the resonance loop solved implicitly,
// and a tanh saturator at the input so high resonance self-oscillates at a bounded level.

#include <algorithm>
#include <cmath>

namespace ohm {

inline float softClip(float x) {
    x = std::clamp(x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}

class Ladder {
public:
    void prepare(float sampleRate) { fs = sampleRate; reset(); }
    void reset() { s[0] = s[1] = s[2] = s[3] = 0.0f; }

    // cutoffHz: corner frequency; resonance 0..1 (self-oscillates near 1); drive 0..1.
    float process(float x, float cutoffHz, float resonance, float drive) {
        const float fc = std::clamp(cutoffHz, 10.0f, 0.45f * fs);
        const float g = std::tan(3.14159265f * fc / fs);
        const float G = g / (1.0f + g);
        const float b = 1.0f - G;
        const float k = 4.2f * resonance;

        const float inGain = 1.0f + 3.0f * drive;
        // Partly make up the bass a ladder loses as resonance rises.
        const float xin = x * inGain * (1.0f + 0.5f * resonance);

        const float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
        const float S = G3 * b * s[0] + G2 * b * s[1] + G * b * s[2] + b * s[3];
        const float y4 = (G4 * xin + S) / (1.0f + k * G4);

        float u = softClip(xin - k * y4);
        for (float& st : s) {
            const float v = (u - st) * G;
            const float y = v + st;
            st = y + v;
            u = y;
        }
        return u / (1.0f + 1.5f * drive);
    }

private:
    float fs = 48000.0f;
    float s[4] = {0, 0, 0, 0};
};

} // namespace ohm
