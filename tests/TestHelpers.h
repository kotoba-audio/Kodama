#pragma once

#include "dsp/DspCommon.h"

#include <cmath>
#include <vector>

namespace kotoba::kodama::test
{
inline bool allFinite(const std::vector<float>& x)
{
    for (float v : x)
        if (!std::isfinite(v))
            return false;
    return true;
}

inline float peakAbs(const std::vector<float>& x)
{
    float p = 0.0f;
    for (float v : x)
        p = std::max(p, std::abs(v));
    return p;
}
} // namespace kotoba::kodama::test
