// DSP-level tests of the delay, adapted from Nami's tests/FxTests.cpp.
#include "TestHelpers.h"
#include "dsp/Delay.h"
#include "state/Parameters.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace kotoba::kodama;
using namespace kotoba::kodama::dsp;
using namespace kotoba::kodama::test;
using Catch::Matchers::WithinAbs;

namespace
{
constexpr double sr = 48000.0;

/** Runs the delay over stereo buffers in blocks of `block` samples (<= kMaxChunk). */
void run(Delay& fx, std::vector<float>& l, std::vector<float>& r, const DelayParams& p, int block = 128,
         double bpm = 120.0)
{
    for (size_t pos = 0; pos < l.size(); pos += static_cast<size_t>(block))
    {
        const int n = static_cast<int>(std::min(static_cast<size_t>(block), l.size() - pos));
        fx.process(l.data() + pos, r.data() + pos, n, p, bpm);
    }
}

std::vector<float> sine(double hz, double seconds, float amp = 1.0f)
{
    std::vector<float> x(static_cast<size_t>(seconds * sr));
    for (size_t i = 0; i < x.size(); ++i)
        x[i] = amp * static_cast<float>(std::sin(2.0 * 3.14159265358979 * hz * static_cast<double>(i) / sr));
    return x;
}

/** Plain value of `param` at normalised position `u` (host mapping). */
float plainAt(Param param, float u)
{
    return paramRange(param).convertFrom0to1(u);
}
} // namespace

TEST_CASE("DelayParams defaults match the parameter layout", "[delay][params]")
{
    const DelayParams p;
    CHECK(p.timeMs == paramSpec(Param::Time).def);
    CHECK(p.sync == (paramSpec(Param::Sync).def >= 0.5f));
    CHECK(p.division == static_cast<int>(paramSpec(Param::Division).def));
    CHECK(p.feedback == paramSpec(Param::Feedback).def);
    CHECK(p.pingPong == (paramSpec(Param::PingPong).def >= 0.5f));
    CHECK(p.toneHz == paramSpec(Param::Tone).def);
    CHECK(p.mix == paramSpec(Param::Mix).def);
}

TEST_CASE("Synced delay echoes on the beat, ping-pong alternates sides", "[delay]")
{
    Delay d;
    d.prepare(sr);
    DelayParams p;
    p.sync = true;
    p.division = 7; // 1/4 -> 500 ms at 120 bpm
    p.feedback = 0.5f;
    p.mix = 1.0f;
    p.toneHz = 20000.0f;
    p.pingPong = true;
    std::vector<float> l(static_cast<size_t>(sr * 1.6)), r(l.size());
    l[0] = r[0] = 1.0f;
    run(d, l, r, p);
    auto argmax = [](const std::vector<float>& x, size_t from, size_t to)
    {
        size_t best = from;
        for (size_t i = from; i < to; ++i)
            if (std::abs(x[i]) > std::abs(x[best]))
                best = i;
        return best;
    };
    const size_t first = argmax(l, 100, 36000);
    CHECK(std::abs(static_cast<long>(first) - 24000) <= 2);
    CHECK(peakAbs({r.begin() + 100, r.begin() + 36000}) < 1.0e-3f); // first echo left only
    const size_t second = argmax(r, 36000, 60000);
    CHECK(std::abs(static_cast<long>(second) - 48000) <= 2); // second echo right
    CHECK_THAT(Delay::delayMs(p, 90.0), WithinAbs(666.667, 0.01));
}

TEST_CASE("Free time is used when sync is off; stereo mode keeps the sides apart", "[delay]")
{
    Delay d;
    d.prepare(sr);
    DelayParams p;
    p.sync = false;
    p.timeMs = 250.0f;
    p.pingPong = false;
    p.feedback = 0.0f;
    p.mix = 1.0f;
    p.toneHz = 20000.0f;
    CHECK_THAT(Delay::delayMs(p, 140.0), WithinAbs(250.0, 1e-4));

    std::vector<float> l(static_cast<size_t>(sr * 0.5)), r(l.size());
    l[0] = 1.0f; // left only
    run(d, l, r, p);
    size_t best = 1;
    for (size_t i = 1; i < l.size(); ++i)
        if (std::abs(l[i]) > std::abs(l[best]))
            best = i;
    CHECK(std::abs(static_cast<long>(best) - 12000) <= 2);
    CHECK(peakAbs(r) < 1.0e-6f);
}

TEST_CASE("Delay decays to silence without denormals or DC", "[delay][stability]")
{
    Delay d;
    d.prepare(sr);
    DelayParams p;
    p.feedback = 0.5f;

    // 0.2 s of noise, then 12 s of silence.
    std::vector<float> l(static_cast<size_t>(sr * 12.2)), r(l.size());
    Random rng{99u};
    for (size_t i = 0; i < static_cast<size_t>(sr * 0.2); ++i)
        l[i] = r[i] = rng.nextBipolar();
    run(d, l, r, p);
    const size_t tail = l.size() - static_cast<size_t>(sr * 0.5);
    const float tailPeak = std::max(peakAbs({l.begin() + static_cast<long>(tail), l.end()}),
                                    peakAbs({r.begin() + static_cast<long>(tail), r.end()}));
    INFO("tail peak " << tailPeak);
    CHECK(tailPeak < 1.0e-4f);
    for (size_t i = tail; i < l.size(); ++i)
        if (l[i] != 0.0f && std::abs(l[i]) < std::numeric_limits<float>::min())
            FAIL("denormal in the tail");
}

TEST_CASE("Delay stays finite and bounded under random settings", "[delay][stability]")
{
    const double rate = GENERATE(44100.0, 48000.0, 96000.0);
    INFO("sample rate " << rate);
    Delay d;
    d.prepare(rate);
    Random rng{0xBEEFu + static_cast<uint32_t>(rate)};

    std::vector<float> l(static_cast<size_t>(rate * 8)), r(l.size());
    for (size_t i = 0; i < l.size(); ++i)
    {
        l[i] = rng.nextBipolar();
        r[i] = rng.nextBipolar();
    }
    // New random settings every 0.5 s, including extremes (feedback 100 %...).
    const auto half = static_cast<size_t>(rate / 2);
    for (size_t pos = 0; pos < l.size(); pos += half)
    {
        auto pick = [&rng]
        {
            const float u = rng.nextFloat();
            return u < 0.2f ? 1.0f : (u < 0.3f ? 0.0f : rng.nextFloat());
        };
        DelayParams p;
        p.timeMs = plainAt(Param::Time, pick());
        p.sync = pick() >= 0.5f;
        p.division = static_cast<int>(std::lround(plainAt(Param::Division, pick())));
        p.feedback = plainAt(Param::Feedback, pick());
        p.pingPong = pick() >= 0.5f;
        p.toneHz = plainAt(Param::Tone, pick());
        p.mix = plainAt(Param::Mix, pick());
        const double bpm = 60.0 + 120.0 * static_cast<double>(rng.nextFloat());
        for (size_t k = pos; k < std::min(l.size(), pos + half); k += 128)
        {
            const int n = static_cast<int>(std::min<size_t>(128, l.size() - k));
            d.process(l.data() + k, r.data() + k, n, p, bpm);
        }
    }
    CHECK(allFinite(l));
    CHECK(allFinite(r));
    const float peak = std::max(peakAbs(l), peakAbs(r));
    INFO("peak " << peak);
    CHECK(peak < 100.0f);
}

TEST_CASE("Delay mix at zero is a transparent bypass", "[delay]")
{
    Delay d;
    d.prepare(sr);
    DelayParams p;
    p.mix = 0.0f;
    auto l = sine(440.0, 0.5, 0.5f), r = sine(660.0, 0.5, 0.5f);
    const auto dl = l, dr = r;
    run(d, l, r, p);
    float worst = 0.0f;
    for (size_t i = 0; i < l.size(); ++i)
        worst = std::max({worst, std::abs(l[i] - dl[i]), std::abs(r[i] - dr[i])});
    CHECK(worst < 1.0e-5f);
}

TEST_CASE("Delay output does not depend on the block size", "[delay]")
{
    // The effect is fully per-sample except the mix ramp, which restarts every block: with a
    // constant mix the result must be identical whatever the block size.
    DelayParams p;
    p.feedback = 0.7f;
    std::vector<float> ref;
    for (int block : {1, 17, 256})
    {
        Delay d;
        d.prepare(sr);
        std::vector<float> l(static_cast<size_t>(sr)), r(l.size());
        Random rng{7u};
        for (size_t i = 0; i < 4800; ++i)
            l[i] = r[i] = rng.nextBipolar();
        run(d, l, r, p, block);
        if (ref.empty())
            ref = l;
        else
            CHECK(l == ref);
    }
}
