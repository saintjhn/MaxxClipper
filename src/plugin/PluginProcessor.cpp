#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace maxxclipper
{
static_assert(std::atomic<float>::is_always_lock_free);
static_assert(std::atomic<unsigned>::is_always_lock_free);
namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout makeParameters()
{
    using juce::AudioParameterBool;
    using juce::AudioParameterChoice;
    using juce::AudioParameterFloat;
    using juce::NormalisableRange;
    using juce::ParameterID;
    const juce::StringArray factors { "1x", "2x", "4x", "8x", "16x", "32x", "64x", "128x", "256x" };

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(
        std::make_unique<AudioParameterFloat>(ParameterID { "input", 1 }, "Input (dB)", NormalisableRange<float> { -24, 24, 0.1f }, 0),
        std::make_unique<AudioParameterFloat>(ParameterID { "output", 1 }, "Output (dB)", NormalisableRange<float> { -24, 24, 0.1f }, 0),
        std::make_unique<AudioParameterFloat>(ParameterID { "level", 1 }, "Clip level (dBFS)", NormalisableRange<float> { -30, 0, 0.1f }, -6),
        std::make_unique<AudioParameterChoice>(ParameterID { "mode", 1 }, "Clip mode", juce::StringArray { "SoftClassic", "SoftPro", "HardClip" }, 0),
        std::make_unique<AudioParameterFloat>(ParameterID { "mix", 1 }, "Soft saturator (%)", NormalisableRange<float> { 0, 100, 1 }, 100),
        std::make_unique<AudioParameterFloat>(ParameterID { "amount", 1 }, "SoftPro amount (%)", NormalisableRange<float> { 25, 100, 1 }, 50),
        std::make_unique<AudioParameterChoice>(ParameterID { "online", 1 }, "Oversampling", factors, 2),
        std::make_unique<AudioParameterChoice>(ParameterID { "offline", 1 }, "Offline oversampling", factors, 4),
        std::make_unique<AudioParameterChoice>(ParameterID { "phase", 1 }, "Filter phase", juce::StringArray { "Linear", "Minimum" }, 0),
        std::make_unique<AudioParameterBool>(ParameterID { "bypass", 1 }, "Bypass", false));
    return layout;
}
}

PluginProcessor::PluginProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "MaxxClipperState", makeParameters()),
      inputDb(parameters.getRawParameterValue("input")),
      outputDb(parameters.getRawParameterValue("output")),
      clipDb(parameters.getRawParameterValue("level")),
      clipMode(parameters.getRawParameterValue("mode")),
      softMix(parameters.getRawParameterValue("mix")),
      amount(parameters.getRawParameterValue("amount")),
      onlineFactor(parameters.getRawParameterValue("online")),
      offlineFactor(parameters.getRawParameterValue("offline")),
      filterPhase(parameters.getRawParameterValue("phase")),
      bypass(parameters.getRawParameterValue("bypass"))
{
    for (unsigned i = 0; i < waveformSize; ++i)
    {
        waveform[i].store(0, std::memory_order_relaxed);
        inputWaveform[i].store(0, std::memory_order_relaxed);
    }
}

bool PluginProcessor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    const auto output = layout.getMainOutputChannelSet();
    return (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo())
        && output == layout.getMainInputChannelSet();
}

void PluginProcessor::RenderPath::reset() noexcept
{
    sampler.reset();
    delay.fill(0);
    position = 0;
}

double PluginProcessor::delaySample(std::array<double, filterOrder>& storage,
                                    unsigned& position, double value) noexcept
{
    const auto result = storage[position];
    storage[position] = value;
    position = (position + 1) % filterOrder;
    return result;
}

void PluginProcessor::prepareToPlay(double rate, int)
{
    sampleRate = rate;
    inputGain.reset(rate, 0.01);
    outputGain.reset(rate, 0.01);
    bypassMix.reset(rate, 0.005);
    inputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain<double>(inputDb->load()));
    outputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain<double>(outputDb->load()));
    bypassMix.setCurrentAndTargetValue(bypass->load() >= 0.5f ? 1.0 : 0.0);
    for (auto& channel : paths)
        for (unsigned index = 0; index < settingCount; ++index)
        {
            auto& path = channel[index];
            const bool minimum = index > 8;
            path.sampler.prepare(1u << (minimum ? index - 8 : index), filterOrder, 0.9,
                                 minimum ? dsp::FilterPhase::minimum : dsp::FilterPhase::linear);
            path.reset();
        }
    const auto online = static_cast<unsigned>(onlineFactor->load());
    const auto factor = isNonRealtime() && online > 0
        ? static_cast<unsigned>(offlineFactor->load()) : online;
    activeSetting = factor > 0 && filterPhase->load() >= 0.5f ? factor + 8 : factor;
    incomingSetting = activeSetting;
    dryDelay = {};
    dryPosition = {};
    warmupRemaining = transitionRemaining = 0;
    fadeSamples = std::max(1u, static_cast<unsigned>(rate * 0.005));
    waveformInterval = std::max(1u, static_cast<unsigned>(rate / 2000));
    waveformDivider = 0;
    rmsMeanSquare = 0;
    // All paths share the same host latency so changing the offline factor
    // or bypass state cannot move the output relative to the host timeline.
    setLatencySamples(filterOrder);
}

void PluginProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    process(audio, false);
}

void PluginProcessor::processBlockBypassed(juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    process(audio, true);
}

void PluginProcessor::process(juce::AudioBuffer<float>& audio, bool hostBypassed)
{
    juce::ScopedNoDenormals noDenormals;
    const auto channels = static_cast<unsigned>(std::min(audio.getNumChannels(), 2));
    if (channels == 0)
        return;

    const auto online = static_cast<unsigned>(onlineFactor->load());
    const auto factor = isNonRealtime() && online > 0
        ? static_cast<unsigned>(offlineFactor->load()) : online;
    const auto desired = factor > 0 && filterPhase->load() >= 0.5f ? factor + 8 : factor;
    if (desired != activeSetting && warmupRemaining == 0 && transitionRemaining == 0)
    {
        incomingSetting = desired;
        for (unsigned ch = 0; ch < channels; ++ch)
            paths[ch][incomingSetting].reset();
        warmupRemaining = 2 * filterOrder;
    }

    inputGain.setTargetValue(juce::Decibels::decibelsToGain<double>(inputDb->load()));
    outputGain.setTargetValue(juce::Decibels::decibelsToGain<double>(outputDb->load()));
    bypassMix.setTargetValue(hostBypassed || bypass->load() >= 0.5f ? 1.0 : 0.0);
    const auto level = juce::Decibels::decibelsToGain<double>(clipDb->load());
    const auto mode = static_cast<dsp::ClipMode>(static_cast<int>(clipMode->load()));
    const auto mix = softMix->load() * 0.01;
    const auto proAmount = amount->load() * 0.01;
    const dsp::ClipCurve saturate(level, mode, mix, proAmount);

    double inPeak = 0;
    double outPeak = 0;
    const auto rmsAlpha = std::exp(-1.0 / (0.3 * sampleRate));
    for (int i = 0; i < audio.getNumSamples(); ++i)
    {
        const auto gainIn = inputGain.getNextValue();
        const auto gainOut = outputGain.getNextValue();
        const auto dryMix = bypassMix.getNextValue();
        const double blend = transitionRemaining == 0 ? 0.0
            : 1.0 - static_cast<double>(transitionRemaining) / fadeSamples;
        double power = 0;
        const auto firstInput = audio.getSample(0, i);
        for (unsigned ch = 0; ch < channels; ++ch)
        {
            auto* samples = audio.getWritePointer(static_cast<int>(ch));
            const double input = samples[i];
            const auto dry = delaySample(dryDelay[ch], dryPosition[ch], input);
            const auto render = [&](unsigned setting)
            {
                auto& path = paths[ch][setting];
                const auto wet = path.sampler.process(input * gainIn, saturate);
                return path.sampler.latencySamples() == 0
                    ? delaySample(path.delay, path.position, wet) : wet;
            };
            auto wet = render(activeSetting);
            if (warmupRemaining > 0 || transitionRemaining > 0)
                wet += blend * (render(incomingSetting) - wet);
            const auto output = wet * gainOut * (1 - dryMix) + dry * dryMix;
            samples[i] = static_cast<float>(output);
            inPeak = std::max(inPeak, std::abs(input));
            outPeak = std::max(outPeak, std::abs(output));
            power += output * output;
        }

        if (++waveformDivider >= waveformInterval)
        {
            waveformDivider = 0;
            const auto index = waveformWrite.load(std::memory_order_relaxed);
            inputWaveform[index].store(firstInput, std::memory_order_relaxed);
            waveform[index].store(audio.getSample(0, i), std::memory_order_relaxed);
            waveformWrite.store((index + 1) % waveformSize, std::memory_order_release);
        }

        rmsMeanSquare = rmsAlpha * rmsMeanSquare + (1 - rmsAlpha) * power / channels;
        if (warmupRemaining > 0)
        {
            if (--warmupRemaining == 0)
                transitionRemaining = fadeSamples;
        }
        else if (transitionRemaining > 0 && --transitionRemaining == 0)
            activeSetting = incomingSetting;
    }
    inputPeak.store(static_cast<float>(inPeak), std::memory_order_relaxed);
    outputPeak.store(static_cast<float>(outPeak), std::memory_order_relaxed);
    outputRms.store(static_cast<float>(std::sqrt(rmsMeanSquare)), std::memory_order_relaxed);
    computedClipLevel.store(static_cast<float>(level * outputGain.getCurrentValue()), std::memory_order_relaxed);
}

bool PluginProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor(*this);
}

void PluginProcessor::getStateInformation(juce::MemoryBlock& data)
{
    if (const auto xml = parameters.copyState().createXml())
        copyXmlToBinary(*xml, data);
}

void PluginProcessor::setStateInformation(const void* data, int size)
{
    if (const auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(parameters.state.getType().toString()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new maxxclipper::PluginProcessor();
}
