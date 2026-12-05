#pragma once
// Band-limited oscillator (polyBLEP) with the classic six waveforms.

#include <algorithm>
#include <cmath>

namespace ohm {

enum class Wave { Triangle = 0, TriSaw, Saw, Square, WidePulse, NarrowPulse };

// Smooths the step at a discontinuity; t is phase in [0,1), dt the phase increment.
inline float polyBlep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

class Oscillator {
public:
    void reset(float phase = 0.0f) { ph = phase; }

    float process(float freq, float sampleRate, Wave w) {
        const float dt = std::clamp(freq / sampleRate, 0.0f, 0.49f);
        const float t = ph;
        float out = 0.0f;
        switch (w) {
            case Wave::Triangle:
                out = 4.0f * std::abs(t - 0.5f) - 1.0f;
                break;
            case Wave::Saw:
                out = saw(t, dt);
                break;
            case Wave::TriSaw:
                out = 0.5f * (4.0f * std::abs(t - 0.5f) - 1.0f) + 0.5f * saw(t, dt);
                break;
            case Wave::Square: out = pulse(t, dt, 0.5f); break;
            case Wave::WidePulse: out = pulse(t, dt, 0.3f); break;
            case Wave::NarrowPulse: out = pulse(t, dt, 0.12f); break;
        }
        ph += dt;
        if (ph >= 1.0f) ph -= 1.0f;
        return out;
    }

    float phase() const { return ph; }

private:
    static float saw(float t, float dt) { return 2.0f * t - 1.0f - polyBlep(t, dt); }

    static float pulse(float t, float dt, float pw) {
        float out = t < pw ? 1.0f : -1.0f;
        out += polyBlep(t, dt);
        float t2 = t - pw;
        if (t2 < 0.0f) t2 += 1.0f;
        out -= polyBlep(t2, dt);
        return out - (2.0f * pw - 1.0f); // remove DC so pulse widths don't shift the level
    }

    float ph = 0.0f;
};

} // namespace ohm
