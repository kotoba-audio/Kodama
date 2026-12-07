#pragma once

// Effect building blocks, copied from Nami (src/dsp/fx/FxCommon.h). Only what
// the delay uses is kept; the code itself is unchanged.

#include "dsp/DspCommon.h"

#include <vector>

namespace kotoba::kodama::dsp
{
/** Linear per-sample ramp of a block-rate value (dry/wet, gains). */
class Ramp
{
public:
    void reset(float v) noexcept { last = v; }
    /** Fills `out` with n values going from the previous target to `target`. */
    void fill(float target, float* out, int n) noexcept
    {
        const float start = last < -1.0e8f ? target : last;
        const float step = (target - start) / static_cast<float>(n);
        for (int i = 0; i < n; ++i)
            out[i] = start + step * static_cast<float>(i + 1);
        last = target;
    }

private:
    float last = -1.0e9f;
};

/** Applies `wet` (ramped) between the dry copy and the processed signal. */
inline void mixDryWet(const float* dry, float* wetInOut, const float* wetAmount, int n) noexcept
{
    for (int i = 0; i < n; ++i)
        wetInOut[i] = dry[i] + (wetInOut[i] - dry[i]) * wetAmount[i];
}

/** Power-of-two circular delay line with fractional (cubic) reads. */
class DelayLine
{
public:
    void allocate(int maxDelaySamples)
    {
        int size = 1;
        while (size < maxDelaySamples + 4)
            size <<= 1;
        buffer.assign(static_cast<size_t>(size), 0.0f);
        mask = size - 1;
        write = 0;
    }
    void clear() noexcept { std::fill(buffer.begin(), buffer.end(), 0.0f); }
    void push(float x) noexcept
    {
        buffer[static_cast<size_t>(write)] = x;
        write = (write + 1) & mask;
    }
    /** Delay in samples (>= 1). Must be called after push() for the current sample. */
    float read(float delay) const noexcept
    {
        const float pos = static_cast<float>(write) - 1.0f - delay;
        const int i0 = static_cast<int>(std::floor(pos));
        const float t = pos - static_cast<float>(i0);
        auto at = [this](int i) { return buffer[static_cast<size_t>(i & mask)]; };
        return hermite(at(i0 - 1), at(i0), at(i0 + 1), at(i0 + 2), t);
    }
    float readInt(int delay) const noexcept
    {
        return buffer[static_cast<size_t>((write - 1 - delay) & mask)];
    }
    int capacity() const noexcept { return mask - 3; }

private:
    std::vector<float> buffer;
    int mask = 0;
    int write = 0;
};

/** One-pole low-pass (TPT form). */
class OnePole
{
public:
    void setCutoff(float hz, double sr) noexcept
    {
        const float g =
            std::tan(kPi * std::clamp(hz, 5.0f, static_cast<float>(sr) * 0.49f) / static_cast<float>(sr));
        G = g / (1.0f + g);
    }
    float lp(float x) noexcept
    {
        const float v = (x - s) * G;
        const float y = v + s;
        s = sanitize(y + v);
        return y;
    }
    float hp(float x) noexcept { return x - lp(x); }
    void reset() noexcept { s = 0.0f; }

private:
    float G = 0.5f, s = 0.0f;
};
} // namespace kotoba::kodama::dsp
