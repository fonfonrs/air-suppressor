#pragma once

#include <array>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class AirSuppressorProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numAutoBands = 8;

    AirSuppressorProcessor();
    ~AirSuppressorProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Air Suppressor"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void applyPreset (int index);
    static juce::StringArray getPresetNames();

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void setParam (const char* id, float value);

    struct BlockParams
    {
        bool autoDetect = true;
        bool midSide = false;
        bool delta = false;
        float attackCoef = 0.0f;
        float releaseCoef = 0.0f;
        float slowCoef = 0.0f;
        float thresholdDb = 0.0f;
        float ratio = 1.0f;
        float maxCutDb = 0.0f;
        float manualGain = 1.0f;
        float mix = 1.0f;
        float trimGain = 1.0f;
    };

    struct Band
    {
        juce::dsp::IIR::Filter<float> filter;
        float fast = 0.0f;
        float slow = 0.0f;
    };

    float processChannel (int channel, float input, const BlockParams& p);

    std::array<std::array<Band, numAutoBands>, 2> bands;
    double sampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AirSuppressorProcessor)
};
