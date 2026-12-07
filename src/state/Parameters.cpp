#include "state/Parameters.h"
#include "dsp/SyncDivisions.h"

namespace kotoba::kodama
{
namespace
{
using K = ParamKind;

// Same values as Nami's ParamSpecs.cpp (delay_time, delay_sync, delay_div, delay_feedback,
// delay_pingpong, delay_tone, delay_mix), plus the output gain.
const std::array<ParamSpec, kNumParams> kSpecs{{
    {Param::Time, "time", "Time", K::Float, 1.0f, 2000.0f, 375.0f, 300.0f, "ms"},
    {Param::Sync, "sync", "Sync", K::Bool, 0.0f, 1.0f, 1.0f},
    {Param::Division, "div", "Division", K::Choice, 0.0f, static_cast<float>(dsp::kNumSyncDivisions - 1),
     11.0f, 0.0f, "", dsp::kSyncDivisionNames},
    {Param::Feedback, "feedback", "Feedback", K::Float, 0.0f, 1.0f, 0.4f},
    {Param::PingPong, "pingpong", "Ping-Pong", K::Bool, 0.0f, 1.0f, 1.0f},
    {Param::Tone, "tone", "Tone", K::Float, 500.0f, 20000.0f, 8000.0f, 4000.0f, "Hz"},
    {Param::Mix, "mix", "Mix", K::Float, 0.0f, 1.0f, 0.3f},
    {Param::Output, "output", "Output", K::Float, -24.0f, 12.0f, 0.0f, 0.0f, "dB"},
}};

juce::String unitSuffix(const ParamSpec& s)
{
    return juce::String(s.unit).isEmpty() ? juce::String() : " " + juce::String(s.unit);
}
} // namespace

const ParamSpec& paramSpec(Param p)
{
    return kSpecs[static_cast<size_t>(p)];
}

juce::NormalisableRange<float> paramRange(Param p)
{
    const auto& s = paramSpec(p);
    juce::NormalisableRange<float> r{s.min, s.max};
    if (s.kind != ParamKind::Float)
        r.interval = 1.0f;
    else if (s.centre != 0.0f && s.centre > s.min && s.centre < s.max)
        r.setSkewForCentre(s.centre);
    return r;
}

juce::StringArray paramChoices(Param p)
{
    return juce::StringArray::fromTokens(paramSpec(p).choices, "|", "");
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    for (const auto& s : kSpecs)
    {
        const ParameterID pid{s.id, kParameterVersion};

        switch (s.kind)
        {
        case ParamKind::Float:
        {
            auto attrs = AudioParameterFloatAttributes{}.withLabel(s.unit);
            const auto suffix = unitSuffix(s);
            attrs = attrs.withStringFromValueFunction(
                [suffix](float v, int)
                {
                    const auto a = std::abs(v);
                    const int decimals = a >= 100.0f ? 0 : (a >= 10.0f ? 1 : 2);
                    return String(v, decimals) + suffix;
                });
            layout.add(std::make_unique<AudioParameterFloat>(pid, s.name, paramRange(s.param), s.def, attrs));
            break;
        }
        case ParamKind::Bool:
            layout.add(std::make_unique<AudioParameterBool>(pid, s.name, s.def >= 0.5f));
            break;
        case ParamKind::Choice:
            layout.add(std::make_unique<AudioParameterChoice>(pid, s.name, paramChoices(s.param),
                                                              static_cast<int>(s.def)));
            break;
        }
    }
    return layout;
}
} // namespace kotoba::kodama
