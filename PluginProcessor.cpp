#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

namespace
{
    struct Preset
    {
        const char* name;
        float depth, selectivity, sensitivity, attack, release;
        float centre, width, lowCut, highCut, mix, trim;
        bool autoDetect;
    };

    // Presets são pontos de partida. Ajuste pelo ouvido com faixas reais.
    const std::array<Preset, 9> presets { {
        { "Vocal",               0.40f, 0.50f, 0.50f,   5.0f, 120.0f,  3000.0f, 1.2f,    80.0f, 14000.0f, 1.00f,  0.0f, true  },
        { "Guitar",              0.40f, 0.40f, 0.50f,   8.0f, 150.0f,  2500.0f, 1.5f,   120.0f, 12000.0f, 1.00f,  0.0f, true  },
        { "Piano",               0.30f, 0.30f, 0.60f,  15.0f, 300.0f,  1500.0f, 1.0f,    60.0f, 10000.0f, 0.80f,  0.0f, true  },
        { "Synth",               0.35f, 0.40f, 0.50f,  10.0f, 180.0f,  4000.0f, 1.5f,   150.0f, 14000.0f, 0.90f,  0.0f, true  },
        { "808",                 0.30f, 0.60f, 0.40f,  20.0f, 250.0f,   120.0f, 0.6f,    30.0f,  4000.0f, 1.00f,  0.0f, false },
        { "Hats / Cymbals",      0.50f, 0.60f, 0.40f,   2.0f,  60.0f,  9000.0f, 1.5f,  5000.0f, 18000.0f, 1.00f,  0.0f, true  },
        { "Trap Master Bright",  0.35f, 0.50f, 0.50f,   5.0f, 120.0f,  7000.0f, 2.0f,    40.0f, 16000.0f, 0.70f, -1.0f, true  },
        { "Trap Master Warm",    0.25f, 0.40f, 0.60f,  20.0f, 250.0f,  3500.0f, 2.0f,    30.0f, 12000.0f, 0.60f, -1.0f, true  },
        { "Trap Master Loud",    0.45f, 0.60f, 0.45f,   3.0f, 100.0f,  5000.0f, 2.5f,    40.0f, 16000.0f, 0.90f, -2.0f, true  },
    } };
}

AirSuppressorProcessor::AirSuppressorProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AirSuppressorProcessor::createParameterLayout()
{
    using NR = juce::NormalisableRange<float>;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto addFloat = [&params] (const char* id, const char* name, NR range, float def)
    {
        params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def));
    };
    auto addBool = [&params] (const char* id, const char* name, bool def)
    {
        params.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def));
    };

    addFloat ("depth",       "Depth",       NR (0.0f, 1.0f, 0.001f), 0.5f);
    addFloat ("selectivity", "Selectivity", NR (0.0f, 1.0f, 0.001f), 0.5f);
    addFloat ("sensitivity", "Sensitivity", NR (0.0f, 1.0f, 0.001f), 0.5f);
    addFloat ("attack",      "Attack",      NR (0.5f, 50.0f, 0.1f, 0.5f), 5.0f);
    addFloat ("release",     "Release",     NR (10.0f, 500.0f, 1.0f, 0.5f), 120.0f);
    addFloat ("centre",      "Centre",      NR (200.0f, 12000.0f, 1.0f, 0.3f), 3000.0f);
    addFloat ("width",       "Width",       NR (0.1f, 3.0f, 0.01f), 1.0f);
    addFloat ("lowcut",      "Low Cut",     NR (20.0f, 1000.0f, 1.0f, 0.3f), 40.0f);
    addFloat ("highcut",     "High Cut",    NR (2000.0f, 20000.0f, 1.0f, 0.3f), 16000.0f);
    addFloat ("mix",         "Mix",         NR (0.0f, 1.0f, 0.001f), 1.0f);
    addFloat ("trim",        "Trim",        NR (-12.0f, 12.0f, 0.1f), 0.0f);

    addBool ("autodetect", "Smart Detect", true);
    addBool ("mid_side",   "Mid/Side",     false);
    addBool ("delta",      "Delta",        false);

    return { params.begin(), params.end() };
}

juce::StringArray AirSuppressorProcessor::getPresetNames()
{
    juce::StringArray names;
    for (const auto& p : presets)
        names.add (p.name);
    return names;
}

void AirSuppressorProcessor::setParam (const char* id, float value)
{
    if (auto* param = apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (value));
}

void AirSuppressorProcessor::applyPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    const auto& p = presets[(size_t) index];

    setParam ("depth",       p.depth);
    setParam ("selectivity", p.selectivity);
    setParam ("sensitivity", p.sensitivity);
    setParam ("attack",      p.attack);
    setParam ("release",     p.release);
    setParam ("centre",      p.centre);
    setParam ("width",       p.width);
    setParam ("lowcut",      p.lowCut);
    setParam ("highcut",     p.highCut);
    setParam ("mix",         p.mix);
    setParam ("trim",        p.trim);
    setParam ("autodetect",  p.autoDetect ? 1.0f : 0.0f);
}

void AirSuppressorProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;

    const auto defaults = juce::dsp::IIR::Coefficients<float>::makeBandPass (sr, 1000.0, 1.0);

    for (auto& channel : bands)
        for (auto& band : channel)
        {
            band.filter.coefficients = defaults;
            band.filter.reset();
            band.fast = 0.0f;
            band.slow = 0.0f;
        }
}

bool AirSuppressorProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == out;
}

float AirSuppressorProcessor::processChannel (int ch, float x, const BlockParams& p)
{
    if (! p.autoDetect)
    {
        // Modo manual: um corte fixo na frequência central.
        auto& band = bands[(size_t) ch][0];
        const float bp = band.filter.processSample (x);
        return x - bp * (1.0f - p.manualGain);
    }

    // Modo inteligente: cada banda compara seu nível rápido com a média lenta.
    // Só corta quando ela se destaca, ou seja, quando é ressonância e não o programa normal.
    float out = x;

    for (auto& band : bands[(size_t) ch])
    {
        const float bp    = band.filter.processSample (x);
        const float level = std::abs (bp);

        const float coef = level > band.fast ? p.attackCoef : p.releaseCoef;
        band.fast = coef * band.fast + (1.0f - coef) * level;
        band.slow = p.slowCoef * band.slow + (1.0f - p.slowCoef) * level;

        const float excessDb = juce::Decibels::gainToDecibels (band.fast + 1.0e-7f)
                             - juce::Decibels::gainToDecibels (band.slow + 1.0e-7f)
                             - p.thresholdDb;

        const float reductionDb = excessDb > 0.0f ? juce::jmin (excessDb * p.ratio, p.maxCutDb) : 0.0f;
        const float gain = juce::Decibels::decibelsToGain (-reductionDb);

        out -= bp * (1.0f - gain);
    }

    return out;
}

void AirSuppressorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numChannels = juce::jmin (2, buffer.getNumChannels());
    if (numChannels == 0)
        return;

    const auto numSamples = buffer.getNumSamples();

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    const float depth       = get ("depth");
    const float selectivity = get ("selectivity");
    const float sensitivity = get ("sensitivity");
    const float centre      = get ("centre");
    const float width       = get ("width");
    const float lowCut      = get ("lowcut");
    const float highCut     = get ("highcut");

    BlockParams p;
    p.autoDetect = get ("autodetect") > 0.5f;
    p.midSide    = get ("mid_side") > 0.5f && numChannels == 2;
    p.delta      = get ("delta") > 0.5f;
    p.mix        = get ("mix");
    p.trimGain   = juce::Decibels::decibelsToGain (get ("trim"));

    const double sr = sampleRate;
    p.attackCoef  = (float) std::exp (-1.0 / (get ("attack") * 0.001 * sr));
    p.releaseCoef = (float) std::exp (-1.0 / (get ("release") * 0.001 * sr));
    p.slowCoef    = (float) std::exp (-1.0 / (0.3 * sr));

    p.thresholdDb = 9.0f - 8.0f * sensitivity;
    p.ratio       = 0.5f + 1.5f * depth * (0.5f + 0.5f * selectivity);
    p.maxCutDb    = 2.0f + 10.0f * depth;
    p.manualGain  = juce::Decibels::decibelsToGain (-p.maxCutDb);

    // Largura em oitavas convertida para Q.
    const double bwPow = std::pow (2.0, (double) width);
    const double q     = std::sqrt (bwPow) / (bwPow - 1.0);
    const double maxF  = 0.45 * sr;

    if (p.autoDetect)
    {
        const double lo = juce::jlimit (20.0, maxF, (double) lowCut);
        const double hi = juce::jlimit (lo * 1.05, maxF, (double) highCut);

        for (int i = 0; i < numAutoBands; ++i)
        {
            const double t = (double) i / (double) (numAutoBands - 1);
            const double f = lo * std::pow (hi / lo, t);
            auto coefs = juce::dsp::IIR::Coefficients<float>::makeBandPass (sr, f, q);

            for (int ch = 0; ch < 2; ++ch)
                bands[(size_t) ch][(size_t) i].filter.coefficients = coefs;
        }
    }
    else
    {
        const double f = juce::jlimit (20.0, maxF, (double) centre);
        auto coefs = juce::dsp::IIR::Coefficients<float>::makeBandPass (sr, f, q);

        for (int ch = 0; ch < 2; ++ch)
            bands[(size_t) ch][0].filter.coefficients = coefs;
    }

    float* left  = buffer.getWritePointer (0);
    float* right = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;
    const float k = 0.70710678f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float dryL = left[i];
        const float dryR = right != nullptr ? right[i] : 0.0f;

        float inA = dryL;
        float inB = dryR;
        if (p.midSide)
        {
            inA = (dryL + dryR) * k;
            inB = (dryL - dryR) * k;
        }

        const float wetA = processChannel (0, inA, p);
        const float wetB = right != nullptr ? processChannel (1, inB, p) : 0.0f;

        float wetL = wetA;
        float wetR = wetB;
        if (p.midSide)
        {
            wetL = (wetA + wetB) * k;
            wetR = (wetA - wetB) * k;
        }

        float outL = dryL + (wetL - dryL) * p.mix;
        float outR = right != nullptr ? dryR + (wetR - dryR) * p.mix : 0.0f;

        if (p.delta)
        {
            outL = dryL - outL;
            outR = dryR - outR;
        }

        left[i] = outL * p.trimGain;
        if (right != nullptr)
            right[i] = outR * p.trimGain;
    }
}

juce::AudioProcessorEditor* AirSuppressorProcessor::createEditor()
{
    return new AirSuppressorEditor (*this);
}

void AirSuppressorProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AirSuppressorProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AirSuppressorProcessor();
}
