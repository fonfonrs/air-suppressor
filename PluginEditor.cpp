#include "PluginEditor.h"

AirExciterEditor::AirExciterEditor (AirExciterProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setSize (320, 200);

    for (auto* s : { &midSlider, &highSlider })
    {
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
        addAndMakeVisible (*s);
    }

    for (auto* l : { &midLabel, &highLabel })
    {
        l->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (*l);
    }

    midLabel.setText ("Mid Air", juce::dontSendNotification);
    highLabel.setText ("High Air", juce::dontSendNotification);

    midAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processorRef.apvts, "mid_air", midSlider);
    highAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processorRef.apvts, "high_air", highSlider);
}

void AirExciterEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1e24));
}

void AirExciterEditor::resized()
{
    auto area = getLocalBounds().reduced (10);
    auto left = area.removeFromLeft (area.getWidth() / 2);

    midLabel.setBounds (left.removeFromTop (20));
    midSlider.setBounds (left);

    highLabel.setBounds (area.removeFromTop (20));
    highSlider.setBounds (area);
}
