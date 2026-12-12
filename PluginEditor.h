#pragma once

#include <vector>
#include "PluginProcessor.h"

class AirSuppressorEditor : public juce::AudioProcessorEditor
{
public:
    explicit AirSuppressorEditor (AirSuppressorProcessor&);
    ~AirSuppressorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    AirSuppressorProcessor& processorRef;

    juce::ComboBox presetBox;
    std::vector<std::unique_ptr<Knob>> knobs;

    juce::ToggleButton smartButton, midSideButton, deltaButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> smartAttachment, midSideAttachment, deltaAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AirSuppressorEditor)
};
