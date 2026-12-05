#pragma once
// White and pink noise (Paul Kellet's pink filter), with a per-instance seed.

#include <cstdint>

namespace ohm {

class Noise {
public:
    explicit Noise(uint32_t seed = 0x9E3779B9u) : s(seed ? seed : 1u) {}
    void seed(uint32_t v) { s = v ? v : 1u; }

    float white() {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return static_cast<float>(s) * (2.0f / 4294967296.0f) - 1.0f;
    }

    float pink() {
        const float w = white();
        b0 = 0.99886f * b0 + w * 0.0555179f;
        b1 = 0.99332f * b1 + w * 0.0750759f;
        b2 = 0.96900f * b2 + w * 0.1538520f;
        b3 = 0.86650f * b3 + w * 0.3104856f;
        b4 = 0.55000f * b4 + w * 0.5329522f;
        b5 = -0.7616f * b5 - w * 0.0168980f;
        const float out = b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362f;
        b6 = w * 0.115926f;
        return out * 0.11f;
    }

private:
    uint32_t s;
    float b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
};

} // namespace ohm
