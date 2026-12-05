// DSP tests for Ohmwood's engine. Plain C++ (no JUCE); run with ctest or directly.

#include "dsp/Decimator.h"
#include "dsp/Engine.h"
#include "dsp/Envelope.h"
#include "dsp/Ladder.h"
#include "dsp/Oscillator.h"

#include <cmath>
#include <cstdio>
#include <vector>

static int failures = 0;
#define CHECK(cond, msg)                                                         \
    do {                                                                         \
        if (!(cond)) { std::printf("FAIL: %s (%s:%d)\n", msg, __FILE__, __LINE__); ++failures; } \
        else std::printf("ok:   %s\n", msg);                                      \
    } while (0)

static constexpr float kPi = 3.14159265f;

static float sineRmsThroughLadder(float freq, float cutoff, float res) {
    ohm::Ladder f;
    const float sr = 96000.0f;
    f.prepare(sr);
    double acc = 0.0;
    const int n = 48000;
    for (int i = 0; i < n; ++i) {
        const float y = f.process(0.25f * std::sin(2.0f * kPi * freq * i / sr), cutoff, res, 0.0f);
        if (i > n / 2) acc += y * y;
    }
    return static_cast<float>(std::sqrt(acc / (n / 2)));
}

static void testOscillators() {
    const float sr = 96000.0f;
    for (int w = 0; w < 6; ++w) {
        ohm::Oscillator o;
        double sum = 0.0;
        float peak = 0.0f;
        const int n = 96000;
        for (int i = 0; i < n; ++i) {
            const float y = o.process(440.0f, sr, static_cast<ohm::Wave>(w));
            sum += y;
            peak = std::max(peak, std::abs(y));
        }
        char msg[96];
        std::snprintf(msg, sizeof msg, "wave %d: no DC offset and bounded (mean %.4f, peak %.3f)", w, sum / n, peak);
        CHECK(std::abs(sum / n) < 0.02 && peak < 1.9f, msg); // DC-free narrow pulse peaks at 1 + (1 - 2*0.12)
    }
}

static void testLadder() {
    const float pass = sineRmsThroughLadder(100.0f, 1000.0f, 0.0f);
    const float stop = sineRmsThroughLadder(8000.0f, 1000.0f, 0.0f);
    CHECK(pass > 0.12f, "ladder passes a tone below cutoff");
    CHECK(stop < pass * 0.005f, "ladder cuts 3 octaves above cutoff by > 46 dB (24 dB/oct)");

    // Self-oscillation: a single click at full resonance should ring on, near the cutoff.
    ohm::Ladder f;
    const float sr = 96000.0f;
    f.prepare(sr);
    double acc = 0.0;
    int crossings = 0;
    float prev = 0.0f, peak = 0.0f;
    for (int i = 0; i < 96000; ++i) {
        const float y = f.process(i == 0 ? 1.0f : 0.0f, 1000.0f, 1.0f, 0.0f);
        if (i >= 48000) {
            acc += y * y;
            if (prev <= 0.0f && y > 0.0f) ++crossings;
            peak = std::max(peak, std::abs(y));
        }
        prev = y;
    }
    const float rms = static_cast<float>(std::sqrt(acc / 48000));
    char msg[128];
    std::snprintf(msg, sizeof msg, "ladder self-oscillates at full resonance (rms %.3f, %d Hz, peak %.2f)", rms, crossings * 2, peak);
    CHECK(rms > 0.05f && crossings * 2 > 700 && crossings * 2 < 1300 && peak < 4.0f, msg);

    // Loud input at full resonance stays finite.
    ohm::Ladder g;
    g.prepare(sr);
    bool finite = true;
    for (int i = 0; i < 48000; ++i) {
        const float y = g.process(4.0f * std::sin(2.0f * kPi * 200.0f * i / sr), 5000.0f, 1.0f, 1.0f);
        finite = finite && std::isfinite(y) && std::abs(y) < 20.0f;
    }
    CHECK(finite, "ladder stays bounded with hot input, full drive and resonance");
}

static void testEnvelope() {
    ohm::Envelope e;
    e.prepare(1000.0f);
    e.set(0.01f, 0.1f, 0.5f, 0.1f);
    e.gateOn();
    for (int i = 0; i < 500; ++i) e.process();
    CHECK(std::abs(e.value() - 0.5f) < 0.01f, "envelope settles at sustain");
    e.gateOff();
    for (int i = 0; i < 2000; ++i) e.process();
    CHECK(!e.active(), "envelope goes idle after release");
}

static void testDecimator() {
    ohm::Decimator d;
    std::vector<float> in(2000, 1.0f), out(1000);
    d.process(in.data(), out.data(), 1000);
    CHECK(std::abs(out.back() - 1.0f) < 1e-3f, "decimator has unity DC gain");
}

static float renderRms(ohm::Engine& e, int samples) {
    std::vector<float> L(samples), R(samples);
    e.render(L.data(), R.data(), samples);
    double acc = 0.0;
    bool finite = true;
    for (int i = 0; i < samples; ++i) { acc += L[i] * L[i] + R[i] * R[i]; finite = finite && std::isfinite(L[i]) && std::isfinite(R[i]); }
    return finite ? static_cast<float>(std::sqrt(acc / (2.0 * samples))) : -1.0f;
}

static void testEngine() {
    ohm::Engine e;
    e.prepare(48000.0, 256);
    ohm::EngineParams p;
    p.aR = 0.05f;
    e.setParams(p);

    for (int n = 48; n < 58; ++n) e.noteOn(n, 0.8f);
    const float rms = renderRms(e, 4800);
    CHECK(rms > 0.01f, "poly engine makes sound");
    CHECK(e.activeVoices() == 8, "10 notes on 8 voices: 8 active (oldest stolen)");
    for (int n = 48; n < 58; ++n) e.noteOff(n);
    renderRms(e, 48000);
    CHECK(e.activeVoices() == 0, "all voices free after release");

    e.setSustain(true);
    e.noteOn(60, 1.0f);
    e.noteOff(60);
    renderRms(e, 9600);
    CHECK(e.activeVoices() == 1, "sustain pedal holds a released key");
    e.setSustain(false);
    renderRms(e, 48000);
    CHECK(e.activeVoices() == 0, "lifting the pedal releases it");

    p.mode = ohm::Mode::Mono;
    e.setParams(p);
    e.noteOn(60, 1.0f);
    e.noteOn(64, 1.0f);
    renderRms(e, 4800);
    CHECK(e.activeVoices() == 1, "mono mode plays one voice");
    e.noteOff(64);
    renderRms(e, 4800);
    CHECK(e.activeVoices() == 1, "mono: releasing the top note returns to the held one");
    e.noteOff(60);
    renderRms(e, 48000);
    CHECK(e.activeVoices() == 0, "mono: silent after all keys up");

    p.mode = ohm::Mode::Unison;
    p.voices = 6;
    e.setParams(p);
    e.noteOn(48, 1.0f);
    const float uni = renderRms(e, 4800);
    CHECK(e.activeVoices() == 6 && uni > 0.01f, "unison stacks all 6 voices on one key");
    e.allNotesOff();
    renderRms(e, 48000);
    CHECK(e.activeVoices() == 0, "all notes off");

    // Torture: everything at maximum stays finite.
    p.mode = ohm::Mode::Poly;
    p.voices = 16;
    for (auto& o : p.osc) { o.level = 1.0f; o.wave = ohm::Wave::NarrowPulse; o.octave = 2; }
    p.noiseLevel = 1.0f;
    p.resonance = 1.0f; p.drive = 1.0f; p.cutoff = 20000.0f; p.filterEnvAmount = 1.0f;
    p.modAmount = 1.0f; p.modPitch = p.modFilter = true;
    p.masterGain = 2.0f;
    e.setParams(p);
    for (int n = 100; n < 116; ++n) e.noteOn(n, 1.0f);
    const float hot = renderRms(e, 48000);
    CHECK(hot >= 0.0f && hot < 10.0f, "16 voices at full everything stay finite");
}

int main() {
    testOscillators();
    testLadder();
    testEnvelope();
    testDecimator();
    testEngine();
    std::printf(failures ? "\n%d FAILED\n" : "\nall passed\n", failures);
    return failures ? 1 : 0;
}
