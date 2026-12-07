// Processor-level tests: block sizes, sample rates, extremes, bypass, tempo, state.
#include "TestHelpers.h"
#include "plugin/PluginProcessor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace kotoba::kodama;
using namespace kotoba::kodama::test;
using Catch::Matchers::WithinAbs;

namespace
{
void setParam(KodamaProcessor& proc, Param p, float plainValue)
{
    auto* param = proc.getState().getParameter(paramSpec(p).id);
    REQUIRE(param != nullptr);
    param->setValueNotifyingHost(param->convertTo0to1(plainValue));
}

void prepare(KodamaProcessor& proc, double rate, int block)
{
    proc.setPlayConfigDetails(2, 2, rate, block);
    proc.prepareToPlay(rate, block);
}

/** Processes `in` (stereo, interleaved as two vectors) in host blocks of `block` samples. */
void render(KodamaProcessor& proc, std::vector<float>& l, std::vector<float>& r, int block)
{
    juce::AudioBuffer<float> buffer(2, block);
    juce::MidiBuffer midi;
    for (size_t pos = 0; pos < l.size(); pos += static_cast<size_t>(block))
    {
        const int n = static_cast<int>(std::min(static_cast<size_t>(block), l.size() - pos));
        buffer.setSize(2, n, false, false, true);
        buffer.copyFrom(0, 0, l.data() + pos, n);
        buffer.copyFrom(1, 0, r.data() + pos, n);
        proc.processBlock(buffer, midi);
        std::copy(buffer.getReadPointer(0), buffer.getReadPointer(0) + n, l.begin() + static_cast<long>(pos));
        std::copy(buffer.getReadPointer(1), buffer.getReadPointer(1) + n, r.begin() + static_cast<long>(pos));
    }
}

struct FixedTempo final : juce::AudioPlayHead
{
    juce::Optional<double> bpm;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm(bpm);
        return info;
    }
};

size_t argmaxAbs(const std::vector<float>& x, size_t from, size_t to)
{
    size_t best = from;
    for (size_t i = from; i < to; ++i)
        if (std::abs(x[i]) > std::abs(x[best]))
            best = i;
    return best;
}
} // namespace

TEST_CASE("Plug-in identity and layouts", "[plugin]")
{
    KodamaProcessor proc;
    CHECK(proc.getName() == "Kodama");
    CHECK_FALSE(proc.acceptsMidi());
    CHECK(proc.getLatencySamples() == 0);
    CHECK(proc.getTailLengthSeconds() >= 10.0);

    using L = juce::AudioProcessor::BusesLayout;
    L stereo, mono, monoOut;
    stereo.inputBuses.add(juce::AudioChannelSet::stereo());
    stereo.outputBuses.add(juce::AudioChannelSet::stereo());
    mono.inputBuses.add(juce::AudioChannelSet::mono());
    mono.outputBuses.add(juce::AudioChannelSet::stereo());
    monoOut.inputBuses.add(juce::AudioChannelSet::mono());
    monoOut.outputBuses.add(juce::AudioChannelSet::mono());
    CHECK(proc.checkBusesLayoutSupported(stereo));
    CHECK(proc.checkBusesLayoutSupported(mono));
    CHECK_FALSE(proc.checkBusesLayoutSupported(monoOut));
}

TEST_CASE("Parameters mirror Nami's delay parameters plus an output gain", "[plugin][params]")
{
    KodamaProcessor proc;
    const auto& params = proc.getParameters();
    REQUIRE(params.size() == kNumParams);

    struct Expected
    {
        const char* id;
        float min, max, def;
    };
    const Expected expected[] = {
        {"time", 1.0f, 2000.0f, 375.0f}, {"sync", 0.0f, 1.0f, 1.0f},      {"div", 0.0f, 16.0f, 11.0f},
        {"feedback", 0.0f, 1.0f, 0.4f},  {"pingpong", 0.0f, 1.0f, 1.0f},  {"tone", 500.0f, 20000.0f, 8000.0f},
        {"mix", 0.0f, 1.0f, 0.3f},       {"output", -24.0f, 12.0f, 0.0f},
    };
    for (const auto& e : expected)
    {
        INFO(e.id);
        auto* p = proc.getState().getParameter(e.id);
        REQUIRE(p != nullptr);
        const auto& range = p->getNormalisableRange();
        CHECK(range.start == e.min);
        CHECK(range.end == e.max);
        CHECK_THAT(range.convertFrom0to1(p->getDefaultValue()), WithinAbs(e.def, 1e-3));
        CHECK_THAT(proc.getState().getRawParameterValue(e.id)->load(), WithinAbs(e.def, 1e-3));
    }
    // Skew: same centres as Nami (300 ms, 4 kHz).
    CHECK_THAT(proc.getState().getParameter("time")->getNormalisableRange().convertFrom0to1(0.5f),
               WithinAbs(300.0, 0.01));
    CHECK_THAT(proc.getState().getParameter("tone")->getNormalisableRange().convertFrom0to1(0.5f),
               WithinAbs(4000.0, 0.1));
    CHECK(proc.getState().getParameter("div")->getText(proc.getState().getParameter("div")->getDefaultValue(),
                                                       32) == "1/8 D");
    CHECK(proc.getState().getParameter("tone")->getText(
              proc.getState().getParameter("tone")->getDefaultValue(), 32) == "8000 Hz");
}

TEST_CASE("Silence in gives silence out once the tail is over", "[plugin][stability]")
{
    const double rate = GENERATE(44100.0, 48000.0, 96000.0);
    KodamaProcessor proc;
    prepare(proc, rate, 512);
    setParam(proc, Param::Feedback, 0.5f);

    std::vector<float> l(static_cast<size_t>(rate * 12.0)), r(l.size());
    juce::Random rng(3);
    for (size_t i = 0; i < static_cast<size_t>(rate * 0.2); ++i)
    {
        l[i] = rng.nextFloat() * 2.0f - 1.0f;
        r[i] = rng.nextFloat() * 2.0f - 1.0f;
    }
    render(proc, l, r, 512);
    const auto tail = l.size() - static_cast<size_t>(rate * 0.5);
    const float tailPeak = std::max(peakAbs({l.begin() + static_cast<long>(tail), l.end()}),
                                    peakAbs({r.begin() + static_cast<long>(tail), r.end()}));
    INFO("tail peak " << tailPeak);
    CHECK(tailPeak < 1.0e-4f);

    // Pure silence from a fresh instance: exactly zero.
    KodamaProcessor fresh;
    prepare(fresh, rate, 512);
    std::vector<float> zl(static_cast<size_t>(rate)), zr(zl.size());
    render(fresh, zl, zr, 512);
    CHECK(peakAbs(zl) == 0.0f);
    CHECK(peakAbs(zr) == 0.0f);
}

TEST_CASE("No NaN, infinity or blow-up with every parameter at its extremes", "[plugin][stability]")
{
    const double rate = GENERATE(44100.0, 48000.0, 96000.0);
    const int block = GENERATE(1, 17, 256, 2048);
    INFO("rate " << rate << ", block " << block);

    KodamaProcessor proc;
    prepare(proc, rate, block);
    juce::Random rng(static_cast<juce::int64>(rate) + block);

    std::vector<float> l(static_cast<size_t>(rate * 3.0)), r(l.size());
    for (size_t i = 0; i < l.size(); ++i)
    {
        l[i] = rng.nextFloat() * 2.0f - 1.0f;
        r[i] = rng.nextFloat() * 2.0f - 1.0f;
    }

    // Every 0.25 s, each parameter jumps to its minimum or maximum (first segment: all max).
    const auto segment = static_cast<size_t>(rate * 0.25);
    juce::AudioBuffer<float> buffer(2, block);
    juce::MidiBuffer midi;
    for (size_t pos = 0, seg = 0; pos < l.size(); pos += segment, ++seg)
    {
        for (int i = 0; i < kNumParams; ++i)
        {
            const auto p = static_cast<Param>(i);
            const bool high = seg == 0 || rng.nextBool();
            setParam(proc, p, high ? paramSpec(p).max : paramSpec(p).min);
        }
        std::vector<float> sl(l.begin() + static_cast<long>(pos),
                              l.begin() + static_cast<long>(std::min(l.size(), pos + segment)));
        std::vector<float> sr(r.begin() + static_cast<long>(pos),
                              r.begin() + static_cast<long>(std::min(r.size(), pos + segment)));
        render(proc, sl, sr, block);
        std::copy(sl.begin(), sl.end(), l.begin() + static_cast<long>(pos));
        std::copy(sr.begin(), sr.end(), r.begin() + static_cast<long>(pos));
    }
    CHECK(allFinite(l));
    CHECK(allFinite(r));
    const float peak = std::max(peakAbs(l), peakAbs(r));
    INFO("peak " << peak);
    CHECK(
        peak <
        100.0f); // +12 dB output on full-scale noise plus a ringing feedback path is legit, blow-ups are not
}

TEST_CASE("Mix at zero passes the input through unchanged", "[plugin]")
{
    const int block = GENERATE(1, 17, 256, 2048);
    KodamaProcessor proc;
    prepare(proc, 48000.0, block);
    setParam(proc, Param::Mix, 0.3f);
    setParam(proc, Param::Feedback, 0.8f);

    std::vector<float> l(48000), r(l.size());
    juce::Random rng(11);
    for (size_t i = 0; i < l.size(); ++i)
    {
        l[i] = rng.nextFloat() * 2.0f - 1.0f;
        r[i] = std::sin(static_cast<float>(i) * 0.05f);
    }
    // Fill the delay line with mix > 0, then switch to mix = 0.
    auto warmL = l, warmR = r;
    render(proc, warmL, warmR, block);
    setParam(proc, Param::Mix, 0.0f);

    const auto dl = l, dr = r;
    render(proc, l, r, block);
    // The first block (at most kMaxChunk samples) ramps the mix down; after it the output is the input.
    float worst = 0.0f;
    for (size_t i = 256; i < l.size(); ++i)
        worst = std::max({worst, std::abs(l[i] - dl[i]), std::abs(r[i] - dr[i])});
    CHECK(worst < 1.0e-6f);
}

TEST_CASE("Output gain is applied and ramped", "[plugin]")
{
    KodamaProcessor proc;
    prepare(proc, 48000.0, 256);
    setParam(proc, Param::Mix, 0.0f);
    std::vector<float> l(4096, 0.5f), r(4096, -0.25f);
    render(proc, l, r, 256);
    CHECK_THAT(l.back(), WithinAbs(0.5, 1e-6));

    setParam(proc, Param::Output, -6.0f);
    std::vector<float> l2(4096, 0.5f), r2(4096, -0.25f);
    render(proc, l2, r2, 256);
    const float g = juce::Decibels::decibelsToGain(-6.0f);
    CHECK_THAT(l2.back(), WithinAbs(0.5 * g, 1e-5));
    CHECK_THAT(r2.back(), WithinAbs(-0.25 * g, 1e-5));
    // Ramped over the first chunk: no step at the first sample.
    CHECK(l2[0] > 0.5f * g + 0.01f);
    CHECK(l2[0] <= 0.5f);
}

TEST_CASE("Tempo sync reads the host BPM, 120 BPM without a play head", "[plugin][tempo]")
{
    auto firstEcho = [](KodamaProcessor& proc)
    {
        prepare(proc, 48000.0, 256);
        setParam(proc, Param::Sync, 1.0f);
        setParam(proc, Param::Division, 7.0f); // 1/4
        setParam(proc, Param::PingPong, 0.0f);
        setParam(proc, Param::Mix, 1.0f);
        setParam(proc, Param::Tone, 20000.0f);
        std::vector<float> l(48000), r(l.size());
        l[0] = r[0] = 1.0f;
        render(proc, l, r, 256);
        return argmaxAbs(l, 100, l.size());
    };

    KodamaProcessor noHost;
    CHECK(std::abs(static_cast<long>(firstEcho(noHost)) - 24000) <= 2); // 500 ms

    FixedTempo head;
    head.bpm = 90.0;
    KodamaProcessor withHost;
    withHost.setPlayHead(&head);
    CHECK(std::abs(static_cast<long>(firstEcho(withHost)) - 32000) <= 2); // 666.7 ms

    FixedTempo noTempo; // play head without a tempo: fallback
    KodamaProcessor fallback;
    fallback.setPlayHead(&noTempo);
    CHECK(std::abs(static_cast<long>(firstEcho(fallback)) - 24000) <= 2);
}

TEST_CASE("Mono input is duplicated to both sides", "[plugin]")
{
    KodamaProcessor proc;
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add(juce::AudioChannelSet::mono());
    layout.outputBuses.add(juce::AudioChannelSet::stereo());
    REQUIRE(proc.setBusesLayout(layout));
    proc.prepareToPlay(48000.0, 256);
    setParam(proc, Param::PingPong, 0.0f);
    setParam(proc, Param::Mix, 0.5f);

    juce::AudioBuffer<float> buffer(2, 256);
    juce::MidiBuffer midi;
    juce::Random rng(5);
    for (int b = 0; b < 200; ++b)
    {
        for (int i = 0; i < 256; ++i)
        {
            buffer.setSample(0, i, rng.nextFloat() - 0.5f);
            buffer.setSample(1, i, 123.0f); // garbage the host may leave in the unused channel
        }
        proc.processBlock(buffer, midi);
        for (int i = 0; i < 256; ++i)
            REQUIRE(buffer.getSample(0, i) == buffer.getSample(1, i));
    }
}

TEST_CASE("State round-trips through get/setStateInformation", "[plugin][state]")
{
    KodamaProcessor a;
    const float values[kNumParams] = {820.0f, 0.0f, 4.0f, 0.73f, 0.0f, 2500.0f, 0.61f, -7.5f};
    for (int i = 0; i < kNumParams; ++i)
        setParam(a, static_cast<Param>(i), values[i]);
    a.setUiScale(1.25f);

    juce::MemoryBlock blob;
    a.getStateInformation(blob);

    KodamaProcessor b;
    b.setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto p = static_cast<Param>(i);
        INFO(paramSpec(p).id);
        CHECK_THAT(b.paramValue(p), WithinAbs(a.paramValue(p), 1e-4));
        CHECK_THAT(b.paramValue(p), WithinAbs(values[i], 1e-2));
    }
    CHECK_THAT(b.getUiScale(), WithinAbs(1.25, 1e-6));

    // Garbage is ignored.
    const char junk[] = "not a state";
    b.setStateInformation(junk, sizeof(junk));
    CHECK_THAT(b.paramValue(Param::Time), WithinAbs(820.0, 1e-2));
}
