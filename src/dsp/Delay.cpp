#include "dsp/Delay.h"

namespace kotoba::kodama::dsp
{
float Delay::delayMs(const DelayParams& p, double bpm) noexcept
{
    if (!p.sync)
        return p.timeMs;
    const float beats = kSyncDivisionBeats[std::clamp(p.division, 0, kNumSyncDivisions - 1)];
    return static_cast<float>(beats * 60000.0 / std::max(bpm, 1.0));
}

void Delay::prepare(double sr)
{
    sampleRate = sr;
    for (auto& d : lines)
        d.allocate(static_cast<int>(kMaxSeconds * sr));
    glideCoef = 1.0f - std::exp(-1.0f / (0.05f * static_cast<float>(sr))); // 50 ms glide
    reset();
}

void Delay::reset() noexcept
{
    for (auto& d : lines)
        d.clear();
    for (auto& f : lp)
        f.reset();
    for (auto& f : hp)
        f.reset();
    currentDelay = -1.0f;
    mixRamp.reset(-1.0e9f);
}

void Delay::process(float* l, float* r, int n, const DelayParams& p, double bpm) noexcept
{
    const float maxDelay = static_cast<float>(lines[0].capacity() - 4);
    const float target =
        std::clamp(delayMs(p, bpm) * 0.001f * static_cast<float>(sampleRate), 1.0f, maxDelay);
    if (currentDelay < 0.0f)
        currentDelay = target;
    const float feedback = std::clamp(p.feedback, 0.0f, 1.0f);
    const bool pingPong = p.pingPong;
    for (size_t c = 0; c < 2; ++c)
    {
        lp[c].setCutoff(p.toneHz, sampleRate);
        hp[c].setCutoff(60.0f, sampleRate);
    }
    std::copy(l, l + n, dryL.begin());
    std::copy(r, r + n, dryR.begin());
    mixRamp.fill(p.mix, mix.data(), n);

    for (int i = 0; i < n; ++i)
    {
        currentDelay += (target - currentDelay) * glideCoef;
        const float tapL = lines[0].read(currentDelay);
        const float tapR = lines[1].read(currentDelay);
        // Feedback path: tone LP, rumble HP, soft saturation (keeps 100 % feedback bounded).
        const float fbL = fastTanh(hp[0].hp(lp[0].lp(tapL)) * feedback);
        const float fbR = fastTanh(hp[1].hp(lp[1].lp(tapR)) * feedback);
        if (pingPong)
        {
            lines[0].push(sanitize(0.5f * (l[i] + r[i]) + fbR));
            lines[1].push(sanitize(fbL));
        }
        else
        {
            lines[0].push(sanitize(l[i] + fbL));
            lines[1].push(sanitize(r[i] + fbR));
        }
        l[i] = tapL;
        r[i] = tapR;
    }
    mixDryWet(dryL.data(), l, mix.data(), n);
    mixDryWet(dryR.data(), r, mix.data(), n);
}
} // namespace kotoba::kodama::dsp
