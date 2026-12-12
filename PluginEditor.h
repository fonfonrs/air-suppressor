#pragma once

#include <vector>
#include "PluginProcessor.h"

// Visual próprio do Air Suppressor: cores, knobs com anel e tela de atuação.
class AirLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AirLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;
};

// Mostra a curva de atuação do plugin, calculada a partir dos parâmetros.
class CurveView : public juce::Component, private juce::Timer
{
public:
    explicit CurveView (juce::AudioProcessorValueTreeState& state);
    ~CurveView() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override { repaint(); }

    juce::AudioProcessorValueTreeState& apvts;
};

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

    // Declarado primeiro para ser destruído por último (os componentes usam ele).
    AirLookAndFeel lnf;

    AirSuppressorProcessor& processorRef;
    CurveView curve;

    juce::ComboBox presetBox;
    std::vector<std::unique_ptr<Knob>> knobs;

    juce::ToggleButton smartButton, midSideButton, deltaButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> smartAttachment, midSideAttachment, deltaAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AirSuppressorEditor)
};
