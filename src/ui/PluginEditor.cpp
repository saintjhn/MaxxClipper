#include "PluginEditor.h"

namespace maxxclipper
{
namespace
{
const auto background = juce::Colour::fromRGB(20, 25, 31);
const auto panel = juce::Colour::fromRGB(32, 40, 49);
const auto accent = juce::Colour::fromRGB(97, 224, 184);
constexpr int baseWidth = 820;
constexpr int baseHeight = 520;

float meterFraction(float value)
{
    return juce::jlimit(0.0f, 1.0f, (juce::Decibels::gainToDecibels(value, -60.0f) + 60) / 66);
}
}

PluginEditor::PluginEditor(PluginProcessor& owner)
    : AudioProcessorEditor(owner), processor(owner),
      bypassAttachment(owner.parameters, "bypass", bypass),
      ceilingAttachment(owner.parameters, "limit", ceilingEnabled),
      silenceAttachment(owner.parameters, "silence", silence)
{
    const std::array<const char*, 7> sliderIds { "input", "output", "level", "mix", "amount", "ceiling", "rmsWindow" };
    const std::array<const char*, 7> sliderNames { "Input", "Output", "Clip level", "Soft saturator", "SoftPro amount", "Ceiling", "RMS time" };
    for (std::size_t i = 0; i < knobs.size(); ++i)
    {
        auto& knob = knobs[i];
        knob.label.setText(sliderNames[i], juce::dontSendNotification);
        knob.control.setSliderStyle(juce::Slider::LinearHorizontal);
        knob.control.setTextBoxStyle(juce::Slider::TextBoxRight, false, 62, 22);
        constexpr std::array<const char*, 7> suffixes { " dB", " dB", " dBFS", " %", " %", " dBFS", " ms" };
        knob.control.setTextValueSuffix(suffixes[i]);
        addAndMakeVisible(knob.label);
        addAndMakeVisible(knob.control);
        knob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.parameters, sliderIds[i], knob.control);
    }

    const std::array<const char*, 6> choiceIds { "mode", "online", "offline", "phase", "order", "cutoff" };
    const std::array<const char*, 6> choiceNames { "Clip mode", "Oversampling", "Offline", "Filter phase", "FIR order", "Cutoff" };
    for (std::size_t i = 0; i < choices.size(); ++i)
    {
        auto& choice = choices[i];
        choice.label.setText(choiceNames[i], juce::dontSendNotification);
        const auto* parameter = processor.parameters.getParameter(choiceIds[i]);
        choice.control.addItemList(parameter->getAllValueStrings(), 1);
        addAndMakeVisible(choice.label);
        addAndMakeVisible(choice.control);
        choice.attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.parameters, choiceIds[i], choice.control);
    }

    for (int percent : { 75, 100, 125, 150, 175, 200 })
        zoom.addItem(juce::String(percent) + "%", percent);
    zoom.setSelectedId(100, juce::dontSendNotification);
    zoom.onChange = [this]
    {
        if (zoom.getSelectedId() > 0)
        {
            scale = zoom.getSelectedId() * 0.01f;
            setSize(juce::roundToInt(baseWidth * scale), juce::roundToInt(baseHeight * scale));
        }
    };

    for (auto* component : { &bypass, &showInput, &halfHeight, &fastScroll, &ceilingEnabled, &silence })
        addAndMakeVisible(component);
    addAndMakeVisible(zoom);
    addAndMakeVisible(capture);
    addAndMakeVisible(applyGain);
    addAndMakeVisible(assistantStatus);
    applyGain.setEnabled(false);
    capture.onClick = [this]
    {
        const auto run = processor.assistantRun.fetch_add(1, std::memory_order_acq_rel);
        if (run % 2 == 0)
        {
            capture.setButtonText("Stop capture");
            assistantStatus.setText("Measuring", juce::dontSendNotification);
            applyGain.setEnabled(false);
            return;
        }

        capture.setButtonText("Measure peak");
        const auto measured = processor.assistantMeasuredRun.load(std::memory_order_acquire);
        const auto peak = processor.assistantPeak.load(std::memory_order_relaxed);
        if (measured != run || peak <= 0)
        {
            assistantStatus.setText("No peak captured", juce::dontSendNotification);
            return;
        }
        const auto ceiling = processor.parameters.getRawParameterValue("ceiling")->load();
        const auto target = ceiling - juce::Decibels::gainToDecibels(peak) - 0.1f;
        if (target < -24)
        {
            assistantStatus.setText("Needs below -24 dB", juce::dontSendNotification);
            return;
        }
        suggestedGain = std::min(24.0f, std::floor(target * 10) * 0.1f);
        assistantStatus.setText(juce::String(suggestedGain, 1) + " dB", juce::dontSendNotification);
        applyGain.setEnabled(true);
    };
    applyGain.onClick = [this]
    {
        auto* parameter = processor.parameters.getParameter("output");
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost(parameter->convertTo0to1(suggestedGain));
        parameter->endChangeGesture();
        applyGain.setEnabled(false);
    };
    setSize(baseWidth, baseHeight);
    startTimerHz(30);
}

void PluginEditor::resized()
{
    const auto size = [this](int v) { return juce::roundToInt(v * scale); };
    auto area = getLocalBounds().reduced(size(15));
    auto header = area.removeFromTop(size(40));
    zoom.setBounds(header.removeFromRight(size(90)).reduced(size(3)));
    bypass.setBounds(header.removeFromRight(size(80)));
    silence.setBounds(header.removeFromRight(size(118)));
    ceilingEnabled.setBounds(header.removeFromRight(size(80)));
    auto controls = area.removeFromLeft(size(310));
    for (auto& knob : knobs)
    {
        auto row = controls.removeFromTop(size(32));
        knob.label.setBounds(row.removeFromLeft(size(110)));
        knob.control.setBounds(row.reduced(size(4)));
    }
    for (auto& choice : choices)
    {
        auto row = controls.removeFromTop(size(30));
        choice.label.setBounds(row.removeFromLeft(size(110)));
        choice.control.setBounds(row.reduced(size(4)));
    }

    area.removeFromLeft(size(12));
    auto meterColumn = area.removeFromRight(size(110));
    meterArea = meterColumn.reduced(size(4));
    transferArea = area.removeFromTop(size(245)).reduced(size(4));
    auto waveformControls = area.removeFromTop(size(30));
    showInput.setBounds(waveformControls.removeFromLeft(size(80)));
    halfHeight.setBounds(waveformControls.removeFromLeft(size(110)));
    fastScroll.setBounds(waveformControls.removeFromLeft(size(70)));
    auto assistant = area.removeFromBottom(size(32));
    capture.setBounds(assistant.removeFromLeft(size(115)).reduced(size(2)));
    applyGain.setBounds(assistant.removeFromLeft(size(95)).reduced(size(2)));
    assistantStatus.setBounds(assistant);
    waveformArea = area.reduced(size(4));
}

void PluginEditor::paint(juce::Graphics& g)
{
    g.fillAll(background);
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(24 * scale, juce::Font::bold));
    g.drawText("MaxxClipper", getLocalBounds().removeFromTop(juce::roundToInt(52 * scale))
                   .withTrimmedLeft(juce::roundToInt(19 * scale)), juce::Justification::centredLeft);
    drawTransfer(g);
    drawWaveform(g);
    drawMeters(g);
}

void PluginEditor::drawTransfer(juce::Graphics& g)
{
    const auto bounds = transferArea.toFloat();
    g.setColour(panel);
    g.fillRoundedRectangle(bounds, 6);
    g.setFont(juce::FontOptions(13 * scale));
    g.setColour(juce::Colours::lightgrey);
    g.drawText(logPlot ? "Transfer · dB" : "Transfer · linear", transferArea.reduced(8).removeFromTop(20),
               juce::Justification::centredLeft);
    const auto plot = bounds.reduced(12 * scale).withTrimmedTop(22 * scale);
    const auto parameter = [this](const char* id) { return processor.parameters.getRawParameterValue(id)->load(); };
    const auto level = juce::Decibels::decibelsToGain<double>(parameter("level"));
    const auto mode = static_cast<dsp::ClipMode>(static_cast<int>(parameter("mode")));
    const dsp::ClipCurve curve(level, mode, parameter("mix") * 0.01, parameter("amount") * 0.01);
    const auto normalizedY = [this](double y)
    {
        return logPlot ? juce::jlimit(0.0, 1.0, (juce::Decibels::gainToDecibels(y, -60.0) + 60) / 60)
                       : juce::jlimit(0.0, 1.0, y);
    };
    juce::Path line;
    for (int i = 0; i <= 128; ++i)
    {
        const auto x = i / 128.0;
        const auto input = logPlot ? juce::Decibels::decibelsToGain(x * 60 - 60) : x;
        const auto px = plot.getX() + static_cast<float>(x) * plot.getWidth();
        const auto py = plot.getBottom() - static_cast<float>(normalizedY(curve(input))) * plot.getHeight();
        if (i == 0)
            line.startNewSubPath(px, py);
        else
            line.lineTo(px, py);
    }
    g.setColour(accent);
    g.strokePath(line, juce::PathStrokeType(2 * scale));
    const auto peak = processor.inputPeak.load() * juce::Decibels::decibelsToGain(parameter("input"));
    const auto x = plot.getX() + static_cast<float>(normalizedY(peak)) * plot.getWidth();
    const auto y = plot.getBottom() - static_cast<float>(normalizedY(curve(peak))) * plot.getHeight();
    g.fillEllipse(x - 3 * scale, y - 3 * scale, 6 * scale, 6 * scale);
}

void PluginEditor::drawWaveform(juce::Graphics& g)
{
    const auto bounds = waveformArea.toFloat();
    g.setColour(panel);
    g.fillRoundedRectangle(bounds, 6);
    const auto plot = bounds.reduced(6 * scale);
    const auto start = processor.waveformWrite.load(std::memory_order_acquire);
    const unsigned count = fastScroll.getToggleState() ? PluginProcessor::waveformSize / 4
                                                       : PluginProcessor::waveformSize;
    const auto& source = showInput.getToggleState() ? processor.inputWaveform : processor.waveform;
    const auto half = halfHeight.getToggleState();
    juce::Path line;
    for (unsigned i = 0; i < count; ++i)
    {
        const auto value = juce::jlimit(-1.0f, 1.0f, source[(start + PluginProcessor::waveformSize - count + i)
                                                           % PluginProcessor::waveformSize].load());
        const auto x = plot.getX() + static_cast<float>(i) * plot.getWidth() / static_cast<float>(count - 1);
        const auto y = half ? plot.getBottom() - std::abs(value) * plot.getHeight()
                            : plot.getCentreY() - value * plot.getHeight() * 0.5f;
        if (i == 0)
            line.startNewSubPath(x, y);
        else
            line.lineTo(x, y);
    }
    g.setColour(accent);
    g.strokePath(line, juce::PathStrokeType(scale));
}

void PluginEditor::drawMeters(juce::Graphics& g)
{
    g.setColour(panel);
    g.fillRoundedRectangle(meterArea.toFloat(), 6);
    auto boxes = meterArea.reduced(juce::roundToInt(7 * scale));
    auto labels = boxes.removeFromTop(juce::roundToInt(22 * scale));
    auto maxima = boxes.removeFromBottom(juce::roundToInt(90 * scale));
    const auto width = boxes.getWidth() / 3;
    const std::array<float, 3> levels { inHold, outHold, rms };
    const std::array<const char*, 3> names { "In", "Out", "RMS" };
    g.setFont(juce::FontOptions(11 * scale));
    for (std::size_t i = 0; i < levels.size(); ++i)
    {
        g.setColour(juce::Colours::lightgrey);
        g.drawText(names[i], labels.removeFromLeft(width), juce::Justification::centred);
        const auto track = boxes.removeFromLeft(width).toFloat().reduced(3 * scale);
        g.setColour(background);
        g.fillRect(track);
        g.setColour(accent);
        g.fillRect(track.withTop(track.getBottom() - track.getHeight() * meterFraction(levels[i])));
    }

    const auto readout = [](float value) { return juce::String(juce::Decibels::gainToDecibels(value, -120.0f), 1); };
    const auto height = maxima.getHeight() / 5;
    g.setColour(juce::Colours::lightgrey);
    g.drawText("Max " + readout(maxPeak), maxima.removeFromTop(height), juce::Justification::centred);
    g.drawText("RMS " + readout(maxRms), maxima.removeFromTop(height), juce::Justification::centred);
    g.drawText("Clip " + readout(processor.computedClipLevel.load()), maxima.removeFromTop(height), juce::Justification::centred);
    g.drawText("Δ peak " + juce::String(processor.gainPeakDb.load(), 1),
               maxima.removeFromTop(height), juce::Justification::centred);
    g.drawText("Δ RMS " + juce::String(processor.gainRmsDb.load(), 1),
               maxima, juce::Justification::centred);
}

void PluginEditor::timerCallback()
{
    inHold = std::max(inHold * 0.93f, processor.inputPeak.load());
    outHold = std::max(outHold * 0.93f, processor.outputPeak.load());
    rms = processor.outputRms.load();
    maxPeak = processor.maxPeak.load();
    maxRms = processor.maxRms.load();
    repaint();
}

void PluginEditor::mouseDown(const juce::MouseEvent& event)
{
    if (transferArea.contains(event.getPosition()))
        logPlot = !logPlot;
    if (meterArea.contains(event.getPosition()))
    {
        processor.meterReset.fetch_add(1, std::memory_order_relaxed);
        maxPeak = 0;
        maxRms = 0;
        inHold = 0;
        outHold = 0;
    }
    repaint();
}
}
