#pragma once

#include "PluginProcessor.h"

namespace maxxclipper
{
class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor(PluginProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;

private:
    struct Knob
    {
        juce::Label label;
        juce::Slider control;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct Choice
    {
        juce::Label label;
        juce::ComboBox control;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
    };

    void timerCallback() override;
    void drawTransfer(juce::Graphics&);
    void drawWaveform(juce::Graphics&);
    void drawMeters(juce::Graphics&);

    PluginProcessor& processor;
    std::array<Knob, 7> knobs;
    std::array<Choice, 6> choices;
    juce::ToggleButton bypass { "Bypass" };
    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAttachment;
    juce::ToggleButton ceilingEnabled { "Ceiling" }, silence { "Silence bypass" };
    juce::AudioProcessorValueTreeState::ButtonAttachment ceilingAttachment, silenceAttachment;
    juce::TextButton capture { "Measure peak" }, applyGain { "Apply gain" };
    juce::Label assistantStatus;
    juce::ComboBox zoom;
    float suggestedGain = 0;
    juce::ToggleButton showInput { "Input" }, halfHeight { "Half height" }, fastScroll { "Fast" };
    juce::Rectangle<int> transferArea, waveformArea, meterArea;
    float scale = 1.0f;
    bool logPlot = false;
    float inHold = 0, outHold = 0, rms = 0, maxPeak = 0, maxRms = 0;
};
}
