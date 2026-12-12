#include "PluginEditor.h"

AirSuppressorEditor::AirSuppressorEditor (AirSuppressorProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setSize (720, 470);

    presetBox.addItemList (AirSuppressorProcessor::getPresetNames(), 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this] { processorRef.applyPreset (presetBox.getSelectedItemIndex()); };
    addAndMakeVisible (presetBox);

    struct Def { const char* id; const char* text; };
    static const Def defs[] = {
        { "depth",       "Depth" },
        { "selectivity", "Selectivity" },
        { "sensitivity", "Sensitivity" },
        { "attack",      "Attack" },
        { "release",     "Release" },
        { "centre",      "Centre" },
        { "width",       "Width" },
        { "lowcut",      "Low Cut" },
        { "highcut",     "High Cut" },
        { "mix",         "Mix" },
        { "trim",        "Trim" }
    };

    for (const auto& d : defs)
    {
        auto knob = std::make_unique<Knob>();

        knob->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
        knob->label.setText (d.text, juce::dontSendNotification);
        knob->label.setJustificationType (juce::Justification::centred);

        addAndMakeVisible (knob->slider);
        addAndMakeVisible (knob->label);

        knob->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processorRef.apvts, d.id, knob->slider);

        knobs.push_back (std::move (knob));
    }

    smartButton.setButtonText ("Smart Detect");
    midSideButton.setButtonText ("Mid/Side");
    deltaButton.setButtonText ("Delta");

    for (auto* b : { &smartButton, &midSideButton, &deltaButton })
        addAndMakeVisible (*b);

    smartAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processorRef.apvts, "autodetect", smartButton);
    midSideAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processorRef.apvts, "mid_side", midSideButton);
    deltaAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processorRef.apvts, "delta", deltaButton);

    resized();
}

void AirSuppressorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1e24));
}

void AirSuppressorEditor::resized()
{
    auto area = getLocalBounds().reduced (12);

    auto top = area.removeFromTop (32);
    presetBox.setBounds (top.removeFromLeft (220));

    auto bottom = area.removeFromBottom (36);
    const int bw = bottom.getWidth() / 3;
    smartButton.setBounds (bottom.removeFromLeft (bw));
    midSideButton.setBounds (bottom.removeFromLeft (bw));
    deltaButton.setBounds (bottom);

    const int cols = 4;
    const int rows = (int) ((knobs.size() + (size_t) cols - 1) / (size_t) cols);
    const int cellW = area.getWidth() / cols;
    const int cellH = area.getHeight() / rows;

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int c = (int) (i % (size_t) cols);
        const int r = (int) (i / (size_t) cols);

        juce::Rectangle<int> cell (area.getX() + c * cellW, area.getY() + r * cellH, cellW, cellH);
        knobs[i]->label.setBounds (cell.removeFromTop (18));
        knobs[i]->slider.setBounds (cell.reduced (4));
    }
}
