#pragma once

#include "dsp/FxCommon.h"
#include "dsp/SyncDivisions.h"

#include <array>

namespace kotoba::kodama::dsp
{
/** Plain parameter values of the delay, read once per block from the APVTS.
    Defaults are those of the parameter layout. */
struct DelayParams
{
    float timeMs = 375.0f; ///< free time, used when `sync` is off
    bool sync = true;
    int division = 11;     ///< index into kSyncDivisionBeats (1/8 D)
    float feedback = 0.4f; ///< 0 .. 1
    bool pingPong = true;
    float toneHz = 8000.0f; ///< feedback low-pass cutoff
    float mix = 0.3f;       ///< 0 .. 1
};

/** Stereo / ping-pong delay with tempo sync. The feedback path has a low-pass
    (tone), a fixed 60 Hz high-pass and a soft saturator so that feedback = 100%
    rings forever without blowing up. Time changes glide (tape-like).

    The algorithm is Nami's Delay (src/dsp/fx/DelayReverb.*), unchanged: only
    the parameter source (DelayParams instead of Nami's ParamValues) differs. */
class Delay final
{
public:
    static constexpr double kMaxSeconds = 4.0;
    void prepare(double sampleRate); ///< allocates
    void reset() noexcept;
    /** In place, includes the dry/wet mix. n <= kMaxChunk. */
    void process(float* l, float* r, int n, const DelayParams& p, double bpm) noexcept;

    static float delayMs(const DelayParams& p, double bpm) noexcept;

private:
    std::array<DelayLine, 2> lines;
    std::array<OnePole, 2> lp, hp;
    float currentDelay = -1.0f;
    float glideCoef = 0.001f;
    Ramp mixRamp;
    std::array<float, kMaxChunk> dryL{}, dryR{}, mix{};
    double sampleRate = 48000.0;
};
} // namespace kotoba::kodama::dsp
