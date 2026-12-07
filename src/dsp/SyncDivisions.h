#pragma once

// Tempo-sync divisions, copied from Nami (src/state/ModulationIds.h).

#include <iterator>

namespace kotoba::kodama::dsp
{
/** Tempo-sync divisions, in quarter notes. */
inline constexpr float kSyncDivisionBeats[] = {32.0f,       16.0f, 8.0f,   4.0f,        2.0f,  3.0f,
                                               4.0f / 3.0f, 1.0f,  1.5f,   2.0f / 3.0f, 0.5f,  0.75f,
                                               1.0f / 3.0f, 0.25f, 0.375f, 1.0f / 6.0f, 0.125f};
inline constexpr const char* kSyncDivisionNames =
    "8 bars|4 bars|2 bars|1 bar|1/2|1/2 D|1/2 T|1/4|1/4 D|1/4 T|1/8|1/8 D|1/8 T|1/16|1/16 D|1/16 T|1/32";
inline constexpr int kNumSyncDivisions = static_cast<int>(std::size(kSyncDivisionBeats));
} // namespace kotoba::kodama::dsp
