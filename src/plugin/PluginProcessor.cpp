#include "plugin/PluginProcessor.h"
#include "plugin/PluginEditor.h"

namespace kotoba::kodama
{
namespace
{
const juce::Identifier kUiScaleId{"uiScale"};
} // namespace

KodamaProcessor::KodamaProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "KodamaState", createParameterLayout())
{
    for (int i = 0; i < kNumParams; ++i)
    {
        atoms[static_cast<size_t>(i)] = apvts.getRawParameterValue(paramSpec(static_cast<Param>(i)).id);
        jassert(atoms[static_cast<size_t>(i)] != nullptr);
    }
}

void KodamaProcessor::prepareToPlay(double sampleRate, int)
{
    delay.prepare(sampleRate); // the only allocation
    outputRamp.reset(-1.0e9f);
}

void KodamaProcessor::reset()
{
    delay.reset();
    outputRamp.reset(-1.0e9f);
}

bool KodamaProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& in = layouts.getMainInputChannelSet();
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() &&
           (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

dsp::DelayParams KodamaProcessor::snapshotDelayParams() const noexcept
{
    // Same conversions as Nami's ParamValues::asBool (>= 0.5) and asInt (lround).
    dsp::DelayParams p;
    p.timeMs = paramValue(Param::Time);
    p.sync = paramValue(Param::Sync) >= 0.5f;
    p.division = static_cast<int>(std::lround(paramValue(Param::Division)));
    p.feedback = paramValue(Param::Feedback);
    p.pingPong = paramValue(Param::PingPong) >= 0.5f;
    p.toneHz = paramValue(Param::Tone);
    p.mix = paramValue(Param::Mix);
    return p;
}

void KodamaProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if (numSamples == 0 || buffer.getNumChannels() < 2)
        return;

    // Mono input: the right channel of the (stereo) output buffer holds nothing useful yet.
    if (getTotalNumInputChannels() < 2)
    {
        if (getTotalNumInputChannels() == 1)
            buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);
        else
            buffer.clear();
    }
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear(ch, 0, numSamples);

    double bpm = kDefaultBpm;
    if (auto* hostPlayHead = getPlayHead())
        if (const auto pos = hostPlayHead->getPosition())
            bpm = pos->getBpm().orFallback(kDefaultBpm);

    const auto params = snapshotDelayParams();
    const float gain = dsp::dbToGain(paramValue(Param::Output));
    float* l = buffer.getWritePointer(0);
    float* r = buffer.getWritePointer(1);

    for (int pos = 0; pos < numSamples; pos += dsp::kMaxChunk)
    {
        const int n = std::min(dsp::kMaxChunk, numSamples - pos);
        delay.process(l + pos, r + pos, n, params, bpm);
        outputRamp.fill(gain, outputGain.data(), n);
        juce::FloatVectorOperations::multiply(l + pos, outputGain.data(), n);
        juce::FloatVectorOperations::multiply(r + pos, outputGain.data(), n);
    }
}

juce::AudioProcessorEditor* KodamaProcessor::createEditor()
{
    return new KodamaEditor(*this);
}

float KodamaProcessor::getUiScale() const
{
    return std::clamp(static_cast<float>(apvts.state.getProperty(kUiScaleId, 1.0)), 0.75f, 2.0f);
}

void KodamaProcessor::setUiScale(float scale)
{
    apvts.state.setProperty(kUiScaleId, std::clamp(scale, 0.75f, 2.0f), nullptr);
}

void KodamaProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void KodamaProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
} // namespace kotoba::kodama

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new kotoba::kodama::KodamaProcessor();
}
