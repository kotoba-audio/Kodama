#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>

namespace kotoba::kodama
{
/** Every parameter of the plug-in. Ids are what hosts and sessions see: they
    must never change. The delay parameters mirror Nami's `delay_*` parameters
    (same ranges, defaults, skew, units and choices) without the prefix. */
enum class Param : int
{
    Time,
    Sync,
    Division,
    Feedback,
    PingPong,
    Tone,
    Mix,
    Output,
    Count
};

inline constexpr int kNumParams = static_cast<int>(Param::Count);
inline constexpr int kParameterVersion = 1;

enum class ParamKind
{
    Float,
    Bool,
    Choice
};

struct ParamSpec
{
    Param param;
    const char* id;
    const char* name;
    ParamKind kind;
    float min, max, def;
    float centre = 0.0f; ///< value placed at the middle of the knob (0 = linear)
    const char* unit = "";
    const char* choices = ""; ///< '|' separated, for ParamKind::Choice
};

const ParamSpec& paramSpec(Param p);

/** Normalised <-> plain conversion (same mapping as the host sees). */
juce::NormalisableRange<float> paramRange(Param p);

juce::StringArray paramChoices(Param p);

/** Builds the APVTS layout from the spec table. */
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
} // namespace kotoba::kodama
