#pragma once

// Shared DSP helpers, copied from Nami (src/dsp/DspCommon.h and src/dsp/Filters.h).
// Only what the delay uses is kept; the code itself is unchanged.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace kotoba::kodama::dsp
{
inline constexpr float kPi = std::numbers::pi_v<float>;
inline constexpr float kTwoPi = 2.0f * kPi;

/** Internal processing chunk. The effect never sees more than this many
    samples at once, whatever block size the host uses. */
inline constexpr int kMaxChunk = 256;

inline float dbToGain(float db) noexcept
{
    return db <= -100.0f ? 0.0f : std::pow(10.0f, db * 0.05f);
}

/** 4-point, 3rd-order Hermite (Catmull-Rom) interpolation. */
inline float hermite(float xm1, float x0, float x1, float x2, float t) noexcept
{
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * t + c2) * t + c1) * t + x0;
}

/** Small, fast, allocation-free PRNG (xorshift32) usable on the audio thread. */
struct Random
{
    uint32_t state = 0x9e3779b9u;
    explicit Random(uint32_t seed = 0x9e3779b9u) noexcept : state(seed ? seed : 0x9e3779b9u) {}
    uint32_t nextU32() noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }
    /** Uniform in [0, 1). */
    float nextFloat() noexcept { return static_cast<float>(nextU32() >> 8) * (1.0f / 16777216.0f); }
    /** Uniform in [-1, 1). */
    float nextBipolar() noexcept { return nextFloat() * 2.0f - 1.0f; }
};

/** Flushes values that became denormal / non-finite to zero (filter states). */
inline float sanitize(float x) noexcept
{
    return (std::isfinite(x) && std::abs(x) > 1.0e-15f) ? x : 0.0f;
}

/** Fast tanh approximation (Padé 7/6, clamped), |error| < 1e-4 on [-3, 3]. */
inline float fastTanh(float x) noexcept
{
    x = std::clamp(x, -4.97f, 4.97f);
    const float x2 = x * x;
    return x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2))) /
           (135135.0f + x2 * (62370.0f + x2 * (3150.0f + 28.0f * x2)));
}
} // namespace kotoba::kodama::dsp
