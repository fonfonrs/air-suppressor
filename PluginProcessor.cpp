#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr float midMaxBoostDb   = 6.0f;
    constexpr float midCentreHz     = 4000.0f;
    constexpr float highMaxBoostDb  = 6.0f;
    constexpr float highShelfHz     = 10000.0f;
    constexpr float exciterHpHz     = 3000.0f;
    constexpr float exciterMaxMix   = 0.35f;
    constexpr float exciterMaxDrive = 5.0f;
}

AirExciterProcessor::AirExciterProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AirExciterProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mid_air", 1 }, "Mid Air",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "high_air", 1 }, "High Air",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    return { params.begin(), params.end() };
}

void AirExciterProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;

    for (auto& f : midFilters)   f.reset();
    for (auto& f : highFilters)  f.reset();
    for (auto& f : exciterHighPass)
    {
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, exciterHpHz, 0.707f);
        f.reset();
    }
}

bool AirExciterProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == out;
}

void AirExciterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numChannels = juce::jmin (2, buffer.getNumChannels());
    const auto numSamples  = buffer.getNumSamples();

    const float midAmount  = apvts.getRawParameterValue ("mid_air")->load();
    const float highAmount = apvts.getRawParameterValue ("high_air")->load();

    const float midGain    = juce::Decibels::decibelsToGain (midAmount * midMaxBoostDb);
    const float highGain   = juce::Decibels::decibelsToGain (highAmount * highMaxBoostDb);
    const float exciterMix = highAmount * exciterMaxMix;
    const float drive      = 1.0f + highAmount * (exciterMaxDrive - 1.0f);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        midFilters[(size_t) ch].coefficients =
            juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, midCentreHz, 0.7f, midGain);
        highFilters[(size_t) ch].coefficients =
            juce::dsp::IIR::Coefficients<float>::makeHighShelf (currentSampleRate, highShelfHz, 0.707f, highGain);

        auto* data = buffer.getWritePointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            const float dry = data[i];

            float wet = midFilters[(size_t) ch].processSample (dry);
            wet = highFilters[(size_t) ch].processSample (wet);

            // Parallel exciter: high-passed signal, soft-clipped for added harmonics, mixed back in.
            const float hp      = exciterHighPass[(size_t) ch].processSample (dry);
            const float excited = std::tanh (hp * drive);

            data[i] = wet + exciterMix * excited;
        }
    }
}

juce::AudioProcessorEditor* AirExciterProcessor::createEditor()
{
    return new AirExciterEditor (*this);
}

void AirExciterProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AirExciterProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AirExciterProcessor();
}
