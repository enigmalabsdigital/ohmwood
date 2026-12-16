#pragma once
// Global LFO with six shapes. Steps (square, sample & hold) are smoothed by ~1 ms so they
// don't click when they hit the filter or the amp.

#include <cmath>
#include <cstdint>

namespace ohm {

enum class LfoShape { Sine = 0, Triangle, SawUp, SawDown, Square, SampleHold };

// Note lengths for tempo sync, in beats (quarter notes).
inline constexpr int kNumDivisions = 14;
inline const char* const kDivisionNames[kNumDivisions] = {"4 bars", "2 bars", "1/1", "1/2", "1/2.", "1/4", "1/4.",
                                                          "1/4T", "1/8", "1/8.", "1/8T", "1/16", "1/16T", "1/32"};
inline float divisionBeats(int index) {
    static const float beats[kNumDivisions] = {16.0f, 8.0f, 4.0f, 2.0f, 3.0f, 1.0f, 1.5f,
                                               2.0f / 3.0f, 0.5f, 0.75f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f};
    return beats[index < 0 ? 0 : (index >= kNumDivisions ? kNumDivisions - 1 : index)];
}

class Lfo {
public:
    void reset() { phase = 0.0f; out = 0.0f; held = 0.0f; }

    // One sample in -1..1.
    float process(float hz, float sr, LfoShape shape) {
        float v = 0.0f;
        switch (shape) {
            case LfoShape::Sine: v = std::sin(phase * 6.28318531f); break;
            case LfoShape::Triangle: v = phase < 0.5f ? 4.0f * phase - 1.0f : 3.0f - 4.0f * phase; break;
            case LfoShape::SawUp: v = 2.0f * phase - 1.0f; break;
            case LfoShape::SawDown: v = 1.0f - 2.0f * phase; break;
            case LfoShape::Square: v = phase < 0.5f ? 1.0f : -1.0f; break;
            case LfoShape::SampleHold: v = held; break;
        }
        phase += hz / sr;
        if (phase >= 1.0f) {
            phase -= std::floor(phase);
            rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
            held = static_cast<float>(rng) * (2.0f / 4294967296.0f) - 1.0f;
        }
        const float k = 1.0f - std::exp(-1.0f / (0.001f * sr));
        out += (v - out) * k;
        return out;
    }

private:
    float phase = 0.0f, out = 0.0f, held = 0.0f;
    uint32_t rng = 0x2545F491u;
};

} // namespace ohm
