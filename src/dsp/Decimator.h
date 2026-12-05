#pragma once
// 2:1 decimator: windowed-sinc low-pass at the base Nyquist, then keep every other sample.
// The voices run at twice the host rate so the oscillators and the filter alias less.

#include <cmath>

namespace ohm {

class Decimator {
public:
    static constexpr int N = 47;

    Decimator() {
        const int M = N - 1;
        float sum = 0.0f;
        for (int n = 0; n < N; ++n) {
            const float x = static_cast<float>(n) - M * 0.5f;
            const float sinc = x == 0.0f ? 0.5f : std::sin(kPi * 0.5f * x) / (kPi * x);
            const float w = 0.42f - 0.5f * std::cos(2.0f * kPi * n / M) + 0.08f * std::cos(4.0f * kPi * n / M);
            h[n] = sinc * w;
            sum += h[n];
        }
        for (float& c : h) c /= sum;
        reset();
    }

    void reset() {
        for (float& v : buf) v = 0.0f;
        pos = 0;
    }

    // in has 2*n samples, out gets n.
    void process(const float* in, float* out, int n) {
        for (int i = 0; i < n; ++i) {
            push(in[2 * i]);
            push(in[2 * i + 1]);
            float s = 0.0f;
            const float* x = buf + pos;
            for (int k = 0; k < N; ++k) s += h[k] * x[k];
            out[i] = s;
        }
    }

private:
    static constexpr float kPi = 3.14159265358979f;

    void push(float x) {
        buf[pos] = x;
        buf[pos + N] = x;
        pos = (pos + 1) % N;
    }

    float h[N];
    float buf[2 * N];
    int pos = 0;
};

} // namespace ohm
