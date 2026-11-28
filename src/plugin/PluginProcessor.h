#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "ClipCurves.h"
#include "Oversampler.h"

namespace maxxclipper
{
class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();

    const juce::String getName() const override { return "MaxxClipper"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    bool hasEditor() const override;
    juce::AudioProcessorEditor* createEditor() override;
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static constexpr unsigned waveformSize = 256;
    std::array<std::atomic<float>, waveformSize> waveform {}, inputWaveform {};
    std::atomic<unsigned> waveformWrite { 0 };
    std::atomic<float> inputPeak { 0 }, outputPeak { 0 }, outputRms { 0 };
    std::atomic<float> maxPeak { 0 }, maxRms { 0 };
    std::atomic<float> gainPeakDb { 0 }, gainRmsDb { 0 }, assistantPeak { 0 };
    std::atomic<unsigned> meterReset { 0 }, assistantRun { 0 }, assistantMeasuredRun { 0 };
    std::atomic<float> computedClipLevel { 0.5f };

private:
    static constexpr unsigned hostLatency = 96;
    static constexpr unsigned settingsPerConfiguration = 17;
    static constexpr unsigned settingCount = settingsPerConfiguration * 9;
    unsigned selectedSetting() const noexcept;
    struct RenderPath
    {
        dsp::Oversampler sampler;
        std::array<double, hostLatency> delay {};
        unsigned position = 0;
        void reset() noexcept;
    };

    void process(juce::AudioBuffer<float>&, bool hostBypassed);
    static double delaySample(std::array<double, hostLatency>&, unsigned&, double, unsigned delay = hostLatency) noexcept;

    std::array<std::array<RenderPath, settingCount>, 2> paths;
    std::array<std::array<double, hostLatency>, 2> dryDelay {};
    std::array<unsigned, 2> dryPosition {};
    std::array<std::array<double, hostLatency>, 2> preClipDelay {};
    std::array<unsigned, 2> preClipPosition {};
    juce::SmoothedValue<double> silenceMix;
    unsigned silentSamples = 0;
    unsigned lastMeterReset = 0, lastAssistantRun = 0;
    double preMeanSquare = 0, postMeanSquare = 0;
    juce::SmoothedValue<double> inputGain, outputGain, bypassMix;
    double sampleRate = 48000;
    double rmsMeanSquare = 0;
    unsigned activeSetting = 0;
    unsigned incomingSetting = 0;
    unsigned warmupRemaining = 0;
    unsigned transitionRemaining = 0;
    unsigned fadeSamples = 1;
    unsigned waveformDivider = 0;
    unsigned waveformInterval = 1;
    std::atomic<float>* inputDb;
    std::atomic<float>* outputDb;
    std::atomic<float>* clipDb;
    std::atomic<float>* clipMode;
    std::atomic<float>* softMix;
    std::atomic<float>* amount;
    std::atomic<float>* onlineFactor;
    std::atomic<float>* offlineFactor;
    std::atomic<float>* filterPhase;
    std::atomic<float>* bypass;
    std::atomic<float>* order;
    std::atomic<float>* cutoff;
    std::atomic<float>* ceilingEnabled;
    std::atomic<float>* ceiling;
    std::atomic<float>* silence;
    std::atomic<float>* rmsWindow;
};
}
