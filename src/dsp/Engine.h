#pragma once
// Polyphonic engine: voice allocation (poly / mono legato / unison), sustain pedal, pitch bend,
// mod wheel, 2x oversampled rendering and decimation back to the host rate.

#include "Decimator.h"
#include "Effects.h"
#include "Lfo.h"
#include "Params.h"
#include "Voice.h"

#include <algorithm>
#include <vector>

namespace ohm {

class Engine {
public:
    static constexpr int kMaxVoices = 16;

    void prepare(double sampleRate, int maxBlockSize) {
        maxBlock = std::max(1, maxBlockSize);
        hostRate = static_cast<float>(sampleRate);
        const float osRate = hostRate * 2.0f;
        lfoBuf.assign(static_cast<size_t>(maxBlock) * 2, 0.0f);
        lfo.reset();
        chorus.prepare(hostRate);
        delay.prepare(hostRate);
        reverb.prepare(hostRate);
        for (int i = 0; i < kMaxVoices; ++i) voices[i].prepare(osRate, 0x1234567u + 7919u * static_cast<uint32_t>(i + 1));
        osL.assign(static_cast<size_t>(maxBlock) * 2, 0.0f);
        osR.assign(static_cast<size_t>(maxBlock) * 2, 0.0f);
        decL.reset();
        decR.reset();
        held.clear();
        gainSm = params.masterGain;
    }

    void setParams(const EngineParams& p) {
        const bool modeChanged = p.mode != params.mode;
        const int oldVoices = params.voices;
        params = p;
        params.voices = std::clamp(params.voices, 1, kMaxVoices);
        if (modeChanged) { killAll(); return; }
        if (params.voices < oldVoices)
            for (int i = params.voices; i < kMaxVoices; ++i) voices[i].release();
        if (params.mode == Mode::Unison && params.voices != oldVoices && !held.empty()) {
            // Re-stack the held note across the new voice count.
            killAll();
            triggerStack(held.back(), lastVel, -1.0f);
        }
    }

    void noteOn(int note, float velocity) {
        lastVel = velocity;
        const float from = (params.glide > 0.0005f && lastNote >= 0) ? static_cast<float>(lastNote) : -1.0f;

        if (params.mode == Mode::Poly) {
            Voice& v = pickVoice(note);
            v.start(note, velocity, from, 0.0f, 0.0f);
            v.keyDown = true;
            v.age = ++counter;
        } else {
            held.erase(std::remove(held.begin(), held.end(), note), held.end());
            const bool legato = !held.empty() && anyGated();
            held.push_back(note);
            if (legato) {
                for (int i = 0; i < stackSize(); ++i) { voices[i].glideTo(note); voices[i].keyDown = true; }
            } else {
                triggerStack(note, velocity, from);
            }
        }
        lastNote = note;
    }

    void noteOff(int note) {
        if (params.mode == Mode::Poly) {
            for (int i = 0; i < kMaxVoices; ++i) {
                Voice& v = voices[i];
                if (v.gated && v.note == note && v.keyDown) {
                    v.keyDown = false;
                    if (!sustain) v.release();
                }
            }
            return;
        }
        const bool wasCurrent = !held.empty() && held.back() == note;
        held.erase(std::remove(held.begin(), held.end(), note), held.end());
        if (!wasCurrent) return;
        if (!held.empty()) {
            for (int i = 0; i < stackSize(); ++i) voices[i].glideTo(held.back());
            lastNote = held.back();
        } else {
            for (int i = 0; i < stackSize(); ++i) {
                voices[i].keyDown = false;
                if (!sustain) voices[i].release();
            }
        }
    }

    void setSustain(bool down) {
        if (sustain == down) return;
        sustain = down;
        if (down) return;
        for (auto& v : voices)
            if (v.gated && !v.keyDown) v.release();
    }

    void setPitchBend(float normalized) { bend = std::clamp(normalized, -1.0f, 1.0f); }
    void setModWheel(float value) { wheel = std::clamp(value, 0.0f, 1.0f); }
    // Host tempo, for synced LFO and delay.
    void setTempo(double bpm) { if (bpm > 1.0) tempo = static_cast<float>(bpm); }

    void allNotesOff() {
        held.clear();
        sustain = false;
        for (auto& v : voices) { v.keyDown = false; v.release(); }
    }

    void killAll() {
        held.clear();
        for (auto& v : voices) { v.keyDown = false; v.kill(); }
    }

    // Clears effect tails too (e.g. when the host stops and resets).
    void reset() {
        killAll();
        chorus.reset();
        delay.reset();
        reverb.reset();
    }

    void render(float* L, float* R, int n) {
        while (n > 0) {
            const int c = std::min(n, maxBlock);
            renderChunk(L, R, c);
            L += c; R += c; n -= c;
        }
    }

    int activeVoices() const {
        int c = 0;
        for (const auto& v : voices) c += v.active() ? 1 : 0;
        return c;
    }

    const EngineParams& currentParams() const { return params; }

private:
    int stackSize() const { return params.mode == Mode::Unison ? params.voices : 1; }

    bool anyGated() const {
        for (int i = 0; i < stackSize(); ++i) if (voices[i].gated) return true;
        return false;
    }

    void triggerStack(int note, float velocity, float from) {
        const int count = stackSize();
        for (int i = 0; i < count; ++i) {
            const float spread = count > 1 ? (static_cast<float>(i) / (count - 1)) * 2.0f - 1.0f : 0.0f;
            voices[i].start(note, velocity, from, spread * params.unisonDetune * 0.5f, spread * 0.8f);
            voices[i].keyDown = true;
            voices[i].age = ++counter;
        }
    }

    Voice& pickVoice(int note) {
        const int count = params.voices;
        for (int i = 0; i < count; ++i)       // same key again: reuse its voice
            if (voices[i].active() && voices[i].note == note) return voices[i];
        for (int i = 0; i < count; ++i)       // a free voice
            if (!voices[i].active()) return voices[i];
        int best = -1;                        // the quietest released voice
        for (int i = 0; i < count; ++i)
            if (!voices[i].gated && (best < 0 || voices[i].level() < voices[best].level())) best = i;
        if (best >= 0) return voices[best];
        best = 0;                             // otherwise the oldest note
        for (int i = 1; i < count; ++i)
            if (voices[i].age < voices[best].age) best = i;
        return voices[best];
    }

    void renderChunk(float* L, float* R, int n) {
        const int on = n * 2;
        std::fill_n(osL.data(), on, 0.0f);
        std::fill_n(osR.data(), on, 0.0f);
        const float bendSemis = bend * params.bendRange;
        const float voiceGain = params.mode == Mode::Unison ? 1.0f / std::sqrt(static_cast<float>(params.voices)) : 1.0f;
        const float lfoHz = params.lfoSync ? tempo / 60.0f / divisionBeats(params.lfoDivision) : params.lfo2Rate;
        for (int i = 0; i < on; ++i) lfoBuf[static_cast<size_t>(i)] = lfo.process(lfoHz, hostRate * 2.0f, params.lfoShape);
        for (auto& v : voices) v.render(osL.data(), osR.data(), on, params, bendSemis, wheel, voiceGain, lfoBuf.data());
        decL.process(osL.data(), L, n);
        decR.process(osR.data(), R, n);
        for (int i = 0; i < n; ++i) {
            gainSm += (params.masterGain - gainSm) * 0.002f;
            L[i] *= gainSm;
            R[i] *= gainSm;
        }
        chorus.process(L, R, n, params.chorusRate, params.chorusDepth, params.chorusMix);
        const float delayS = params.delaySync ? divisionBeats(params.delayDivision) * 60.0f / tempo : params.delayTime;
        delay.process(L, R, n, delayS, params.delayFeedback, params.delayTone, params.delayPingPong, params.delayMix);
        reverb.process(L, R, n, params.reverbSize, params.reverbDamp, params.reverbMix);
    }

    Voice voices[kMaxVoices];
    EngineParams params;
    std::vector<float> osL, osR, lfoBuf;
    Lfo lfo;
    Chorus chorus;
    StereoDelay delay;
    Reverb reverb;
    float hostRate = 48000.0f, tempo = 120.0f;
    Decimator decL, decR;
    std::vector<int> held;   // mono/unison note stack, last = sounding
    int maxBlock = 512;
    int lastNote = -1;
    float lastVel = 1.0f;
    float bend = 0.0f, wheel = 0.0f, gainSm = 0.5f;
    bool sustain = false;
    uint64_t counter = 0;
};

} // namespace ohm
