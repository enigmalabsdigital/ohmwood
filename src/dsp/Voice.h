#pragma once
// One synth voice: 3 oscillators + noise -> mixer -> ladder filter -> amp, with two contours,
// glide, analog-style pitch drift and the oscillator-3/noise modulation bus.

#include "Envelope.h"
#include "Ladder.h"
#include "Noise.h"
#include "Oscillator.h"
#include "Params.h"

#include <cmath>
#include <cstdint>

namespace ohm {

inline float noteToHz(float note) { return 440.0f * std::exp2((note - 69.0f) / 12.0f); }

class Voice {
public:
    void prepare(float sampleRate, uint32_t seed) {
        sr = sampleRate;
        ladder.prepare(sr);
        filterEnv.prepare(sr);
        ampEnv.prepare(sr);
        noise.seed(seed);
        rng = seed * 2654435761u + 1u;
        for (int i = 0; i < 3; ++i) osc[i].reset(rand01());
        kill();
    }

    // fromNote < 0 means start at the note (no glide).
    void start(int midiNote, float velocity, float fromNote, float detuneSemis, float panPos) {
        note = midiNote;
        vel = velocity;
        target = static_cast<float>(midiNote);
        pitch = fromNote >= 0.0f ? fromNote : target;
        detune = detuneSemis;
        pan = panPos;
        gated = true;
        sinceOn = 0;
        filterEnv.gateOn();
        ampEnv.gateOn();
    }

    // Legato: move to a new note without restarting the contours.
    void glideTo(int midiNote) {
        note = midiNote;
        target = static_cast<float>(midiNote);
    }

    void release() {
        gated = false;
        filterEnv.gateOff();
        ampEnv.gateOff();
    }

    void kill() {
        gated = false;
        filterEnv.kill();
        ampEnv.kill();
        ladder.reset();
    }

    bool active() const { return ampEnv.active(); }
    float level() const { return ampEnv.value(); }

    // Adds n samples into L and R.
    // lfo: one LFO value (-1..1) per sample, shared by all voices.
    void render(float* L, float* R, int n, const EngineParams& p, float bendSemis, float wheel, float gain,
                const float* lfo) {
        if (!active()) return;

        filterEnv.set(p.fA, p.fD, p.fS, p.fR);
        ampEnv.set(p.aA, p.aD, p.aS, p.aR);

        const float glideCoef = p.glide > 0.0005f ? std::exp(-1.0f / (p.glide * sr)) : 0.0f;
        const float smooth = 1.0f - std::exp(-1.0f / (0.005f * sr)); // ~5 ms knob smoothing
        const float cutTarget = std::log2(std::max(p.cutoff, 10.0f));
        if (!smoothInit) { cutSm = cutTarget; resSm = p.resonance; smoothInit = true; }

        const float modAmt = std::min(1.0f, p.modAmount + wheel);
        const float pitchDepth = p.modPitch ? modAmt * modAmt * 12.0f : 0.0f;
        const float filterDepth = p.modFilter ? modAmt * 3.0f : 0.0f;
        const float velGain = 1.0f - p.ampVelocity * (1.0f - vel);
        const float velCut = p.filterVelocity * (vel - 0.5f) * 3.0f;
        const float driftDepth = p.drift * 0.08f; // up to ~8 cents
        const float panL = std::cos((pan + 1.0f) * 0.25f * 3.14159265f);
        const float panR = std::sin((pan + 1.0f) * 0.25f * 3.14159265f);
        const float base = p.tune + bendSemis + detune;
        const Wave w0 = p.osc[0].wave, w1 = p.osc[1].wave, w2 = p.osc[2].wave;
        const float off0 = p.osc[0].octave * 12.0f + p.osc[0].detune;
        const float off1 = p.osc[1].octave * 12.0f + p.osc[1].detune;
        const float off2 = p.osc[2].octave * 12.0f + p.osc[2].detune;
        const float lfoPitchSemis = p.lfoPitch * p.lfoPitch * 12.0f;
        const float lfoFilterOct = p.lfoFilter * 4.0f;
        const float fadeSamples = p.lfoFade * sr;

        for (int i = 0; i < n; ++i) {
            pitch = target + (pitch - target) * glideCoef;
            if (--driftCountdown <= 0) {
                driftCountdown = static_cast<int>(sr * 0.25f);
                for (float& t : driftTarget) t = rand01() * 2.0f - 1.0f;
            }
            for (int k = 0; k < 3; ++k) driftVal[k] += (driftTarget[k] - driftVal[k]) * 0.00005f;

            cutSm += (cutTarget - cutSm) * smooth;
            resSm += (p.resonance - resSm) * smooth;

            const float fe = filterEnv.process();
            const float ae = ampEnv.process();
            const float fade = fadeSamples > 1.0f ? std::min(1.0f, static_cast<float>(sinceOn) / fadeSamples) : 1.0f;
            if (sinceOn < 0x7fffffff) ++sinceOn;
            const float lf = lfo[i] * fade;
            const float keyPitch = pitch + base + lf * lfoPitchSemis;

            const float f3 = p.osc3Lfo ? p.lfoRate : noteToHz(keyPitch + off2 + driftVal[2] * driftDepth);
            const float o3 = osc[2].process(f3, sr, w2);
            const float nz = p.noisePink ? noise.pink() : noise.white();
            const float src = o3 * (1.0f - p.modMix) + nz * p.modMix;
            const float pm = src * pitchDepth;

            const float o1 = osc[0].process(noteToHz(keyPitch + off0 + driftVal[0] * driftDepth + pm), sr, w0);
            const float o2 = osc[1].process(noteToHz(keyPitch + off1 + driftVal[1] * driftDepth + pm), sr, w1);

            const float mix = 0.5f * (o1 * p.osc[0].level + o2 * p.osc[1].level + o3 * p.osc[2].level + nz * p.noiseLevel);

            const float cutOct = cutSm + p.filterEnvAmount * 6.0f * fe + p.keyTrack * (pitch - 60.0f) / 12.0f
                                 + velCut + src * filterDepth + lf * lfoFilterOct;
            const float y = ladder.process(mix, std::exp2(cutOct), resSm, p.drive);

            const float trem = 1.0f - p.lfoAmp * fade * (0.5f - 0.5f * lfo[i]);
            const float out = y * ae * velGain * gain * trem;
            L[i] += out * panL;
            R[i] += out * panR;
        }
        if (!ampEnv.active()) { gated = false; ladder.reset(); }
    }

    int note = -1;
    bool gated = false;
    bool keyDown = false;   // the key is physically held (vs. held by the sustain pedal)
    uint64_t age = 0;       // order of note-ons, for stealing the oldest

private:
    float rand01() {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return static_cast<float>(rng) / 4294967296.0f;
    }

    float sr = 96000.0f;
    Oscillator osc[3];
    Noise noise;
    Ladder ladder;
    Envelope filterEnv, ampEnv;
    float vel = 1.0f, pitch = 60.0f, target = 60.0f, detune = 0.0f, pan = 0.0f;
    float cutSm = 0.0f, resSm = 0.0f;
    bool smoothInit = false;
    float driftVal[3] = {0, 0, 0}, driftTarget[3] = {0, 0, 0};
    int driftCountdown = 0;
    int sinceOn = 0;        // samples since the note started (for the LFO fade-in)
    uint32_t rng = 1;
};

} // namespace ohm
