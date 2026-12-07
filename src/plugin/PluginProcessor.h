#pragma once

#include "dsp/Delay.h"
#include "state/Parameters.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace kotoba::kodama
{
/** Kodama: stereo / ping-pong delay with tempo sync. Stereo in, stereo out
    (a mono input is duplicated to both sides). */
class KodamaProcessor final : public juce::AudioProcessor
{
public:
    static constexpr double kDefaultBpm = 120.0; ///< used when the host gives no tempo
    static constexpr double kTailSeconds = 20.0;

    KodamaProcessor();
    ~KodamaProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Kodama"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return kTailSeconds; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return apvts; }
    /** Plain value of a parameter through the cached atomic (any thread). */
    float paramValue(Param p) const noexcept
    {
        return atoms[static_cast<size_t>(p)]->load(std::memory_order_relaxed);
    }

    /** Editor size, stored with the session. */
    float getUiScale() const;
    void setUiScale(float scale);

private:
    dsp::DelayParams snapshotDelayParams() const noexcept;

    juce::AudioProcessorValueTreeState apvts;
    std::array<std::atomic<float>*, kNumParams> atoms{};
    dsp::Delay delay;
    dsp::Ramp outputRamp;
    std::array<float, dsp::kMaxChunk> outputGain{};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KodamaProcessor)
};
} // namespace kotoba::kodama
