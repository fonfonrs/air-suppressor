#pragma once

#include "PluginProcessor.h"

class AirExciterEditor : public juce::AudioProcessorEditor
{
public:
    explicit AirExciterEditor (AirExciterProcessor&);
    ~AirExciterEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    AirExciterProcessor& processorRef;

    juce::Slider midSlider, highSlider;
    juce::Label midLabel, highLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midAttachment, highAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AirExciterEditor)
};
