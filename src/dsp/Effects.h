#pragma once
// Stereo effects after the voices: chorus -> delay -> reverb. Each one is bypassed when its mix is 0.

#include <algorithm>
#include <cmath>
#include <vector>

namespace ohm {

// Circular buffer with a fractional (linearly interpolated) read.
class DelayLine {
public:
    void resize(int samples) { buf.assign(static_cast<size_t>(std::max(4, samples)), 0.0f); pos = 0; }
    void clear() { std::fill(buf.begin(), buf.end(), 0.0f); }
    void push(float x) { buf[static_cast<size_t>(pos)] = x; if (++pos >= static_cast<int>(buf.size())) pos = 0; }
    // Delay in samples (>= 1) behind the most recent push.
    float read(float delay) const {
        const int size = static_cast<int>(buf.size());
        delay = std::clamp(delay, 1.0f, static_cast<float>(size - 2));
        float r = static_cast<float>(pos) - delay;
        while (r < 0.0f) r += static_cast<float>(size);
        const int i0 = static_cast<int>(r);
        const int i1 = (i0 + 1) % size;
        const float f = r - static_cast<float>(i0);
        return buf[static_cast<size_t>(i0)] + (buf[static_cast<size_t>(i1)] - buf[static_cast<size_t>(i0)]) * f;
    }
    int size() const { return static_cast<int>(buf.size()); }

private:
    std::vector<float> buf = std::vector<float>(4, 0.0f);
    int pos = 0;
};

class Chorus {
public:
    void prepare(float sampleRate) {
        sr = sampleRate;
        l.resize(static_cast<int>(sr * 0.05f));
        r.resize(static_cast<int>(sr * 0.05f));
        phase = 0.0f;
    }
    void reset() { l.clear(); r.clear(); }

    void process(float* L, float* R, int n, float rateHz, float depth, float mix) {
        if (mix <= 0.0001f) return;
        const float inc = rateHz / sr;
        for (int i = 0; i < n; ++i) {
            const float s1 = std::sin(phase * 6.28318531f), s2 = std::sin((phase + 0.25f) * 6.28318531f);
            phase += inc;
            if (phase >= 1.0f) phase -= 1.0f;
            l.push(L[i]);
            r.push(R[i]);
            const float base = 0.007f * sr, swing = depth * 0.005f * sr;
            const float wl = l.read(base + swing * (1.0f + s1));
            const float wr = r.read(base + swing * (1.0f + s2));
            L[i] += (wl - L[i]) * mix * 0.5f;
            R[i] += (wr - R[i]) * mix * 0.5f;
        }
    }

private:
    float sr = 48000.0f, phase = 0.0f;
    DelayLine l, r;
};

class StereoDelay {
public:
    void prepare(float sampleRate) {
        sr = sampleRate;
        l.resize(static_cast<int>(sr * 2.6f));
        r.resize(static_cast<int>(sr * 2.6f));
        smoothedTime = -1.0f;
        lpL = lpR = 0.0f;
    }
    void reset() { l.clear(); r.clear(); lpL = lpR = 0.0f; }

    // timeS: delay time in seconds; tone 0..1 = dark..bright feedback.
    void process(float* L, float* R, int n, float timeS, float feedback, float tone, bool pingPong, float mix) {
        if (mix <= 0.0001f) return;
        const float target = std::clamp(timeS, 0.001f, 2.5f) * sr;
        if (smoothedTime < 0.0f) smoothedTime = target;
        const float glide = 1.0f - std::exp(-1.0f / (0.05f * sr));
        const float cut = 400.0f * std::exp2(tone * 5.5f); // ~400 Hz .. 18 kHz
        const float k = 1.0f - std::exp(-6.28318531f * cut / sr);
        const float fb = std::clamp(feedback, 0.0f, 0.95f);
        for (int i = 0; i < n; ++i) {
            smoothedTime += (target - smoothedTime) * glide;
            const float dl = l.read(smoothedTime), dr = r.read(smoothedTime);
            lpL += (dl - lpL) * k;
            lpR += (dr - lpR) * k;
            if (pingPong) {
                l.push(0.5f * (L[i] + R[i]) + lpR * fb);
                r.push(lpL * fb);
            } else {
                l.push(L[i] + lpL * fb);
                r.push(R[i] + lpR * fb);
            }
            L[i] += dl * mix;
            R[i] += dr * mix;
        }
    }

private:
    float sr = 48000.0f, smoothedTime = -1.0f, lpL = 0.0f, lpR = 0.0f;
    DelayLine l, r;
};

// 8-line feedback delay network with a Householder mix, damping in the loop and two input diffusers.
class Reverb {
public:
    static constexpr int N = 8;

    void prepare(float sampleRate) {
        sr = sampleRate;
        for (auto& d : lines) d.resize(static_cast<int>(sr * 0.16f));
        ap1.resize(static_cast<int>(sr * 0.01f));
        ap2.resize(static_cast<int>(sr * 0.01f));
        std::fill(std::begin(damp), std::end(damp), 0.0f);
        sizeSm = -1.0f;
        refresh = 0;
    }
    void reset() {
        for (auto& d : lines) d.clear();
        ap1.clear(); ap2.clear();
        std::fill(std::begin(damp), std::end(damp), 0.0f);
    }

    void process(float* L, float* R, int n, float size, float dampAmount, float mix) {
        if (mix <= 0.0001f) return;
        static const float baseMs[N] = {29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.3f, 73.1f};
        if (sizeSm < 0.0f) sizeSm = size;
        const float t60 = 0.5f + size * size * 7.5f;                          // seconds
        const float dk = 1.0f - std::exp(-6.28318531f * (1500.0f * std::exp2((1.0f - dampAmount) * 3.5f)) / sr);
        for (int i = 0; i < n; ++i) {
            sizeSm += (size - sizeSm) * 0.0005f;
            if (--refresh <= 0) { // line lengths and loop gains change slowly; refresh every 32 samples
                refresh = 32;
                const float scale = 0.45f + sizeSm * 1.4f;
                for (int k = 0; k < N; ++k) {
                    len[k] = baseMs[k] * 0.001f * sr * scale;
                    gain[k] = std::pow(10.0f, -3.0f * len[k] / (t60 * sr));
                }
            }

            // Input diffusion (two allpasses).
            float x = 0.5f * (L[i] + R[i]);
            x = allpass(ap1, x, 0.0047f * sr, 0.6f);
            x = allpass(ap2, x, 0.0036f * sr, 0.6f);

            float y[N], sum = 0.0f;
            for (int k = 0; k < N; ++k) {
                damp[k] += (lines[k].read(len[k]) - damp[k]) * dk;
                y[k] = damp[k] * gain[k];
                sum += y[k];
            }
            const float h = sum * (2.0f / N);
            float outL = 0.0f, outR = 0.0f;
            for (int k = 0; k < N; ++k) {
                lines[k].push(y[k] - h + ((k & 1) ? -x : x));
                if (k & 1) outR += y[k]; else outL += y[k];
            }
            L[i] += outL * 0.35f * mix;
            R[i] += outR * 0.35f * mix;
        }
    }

private:
    static float allpass(DelayLine& d, float x, float delay, float g) {
        const float delayed = d.read(delay);
        const float v = x + g * delayed;
        d.push(v);
        return delayed - g * v;
    }

    float sr = 48000.0f, sizeSm = -1.0f;
    DelayLine lines[N], ap1, ap2;
    float damp[N] = {}, len[N] = {}, gain[N] = {};
    int refresh = 0;
};

} // namespace ohm
