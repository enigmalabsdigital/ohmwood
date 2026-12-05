#pragma once
// ADSR with exponential, RC-style segments. Retriggering starts the attack from the current
// level (like an analog contour generator), so stolen or legato voices don't click.

#include <algorithm>
#include <cmath>

namespace ohm {

class Envelope {
public:
    enum class Stage { Idle, Attack, Decay, Sustain, Release };

    void prepare(float sampleRate) { sr = sampleRate; }

    void set(float attackS, float decayS, float sustain, float releaseS) {
        sus = std::clamp(sustain, 0.0f, 1.0f);
        attackCoef = coef(attackS, kAttackRatio);
        attackBase = (1.0f + kAttackRatio) * (1.0f - attackCoef);
        decayCoef = coef(decayS, kDecayRatio);
        decayBase = (sus - kDecayRatio) * (1.0f - decayCoef);
        releaseCoef = coef(releaseS, kDecayRatio);
        releaseBase = -kDecayRatio * (1.0f - releaseCoef);
    }

    void gateOn() { stage = Stage::Attack; }
    void gateOff() { if (stage != Stage::Idle) stage = Stage::Release; }
    void kill() { stage = Stage::Idle; out = 0.0f; }

    float process() {
        switch (stage) {
            case Stage::Idle: break;
            case Stage::Attack:
                out = attackBase + out * attackCoef;
                if (out >= 1.0f) { out = 1.0f; stage = Stage::Decay; }
                break;
            case Stage::Decay:
                out = decayBase + out * decayCoef;
                if (out <= sus) { out = sus; stage = Stage::Sustain; }
                break;
            case Stage::Sustain:
                out += (sus - out) * 0.002f; // follow knob moves without stepping
                break;
            case Stage::Release:
                out = releaseBase + out * releaseCoef;
                if (out <= 1.0e-5f) { out = 0.0f; stage = Stage::Idle; }
                break;
        }
        return out;
    }

    bool active() const { return stage != Stage::Idle; }
    Stage currentStage() const { return stage; }
    float value() const { return out; }

private:
    static constexpr float kAttackRatio = 0.3f;
    static constexpr float kDecayRatio = 0.0001f;

    float coef(float seconds, float ratio) const {
        const float samples = std::max(1.0f, seconds * sr);
        return std::exp(-std::log((1.0f + ratio) / ratio) / samples);
    }

    float sr = 48000.0f;
    Stage stage = Stage::Idle;
    float out = 0.0f, sus = 1.0f;
    float attackCoef = 0, attackBase = 0, decayCoef = 0, decayBase = 0, releaseCoef = 0, releaseBase = 0;
};

} // namespace ohm
