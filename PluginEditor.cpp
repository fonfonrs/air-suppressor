#include "PluginEditor.h"

#include <cmath>

namespace
{
    constexpr juce::uint32 colBackground = 0xff111317;
    constexpr juce::uint32 colPanel      = 0xff181b21;
    constexpr juce::uint32 colText       = 0xffd8dce3;
    constexpr juce::uint32 colAccent     = 0xffff7a3d;
    constexpr juce::uint32 colTrack      = 0xff3a414d;
    constexpr juce::uint32 colKnob       = 0xff222730;

    // Eixo de frequência em escala logarítmica entre 20 Hz e 20 kHz.
    float freqToX (float f, float w)   { return w * std::log (f / 20.0f) / std::log (1000.0f); }
    float xToFreq (float x, float w)   { return 20.0f * std::pow (1000.0f, x / w); }

    // 0 dB no topo, -12 dB na base.
    float dbToY (float db, float h)    { return 10.0f + (-db / 12.0f) * (h - 20.0f); }

    // Sino gaussiano em oitavas, centrado em 'centre' com largura 'widthOct'.
    float bell (float f, float centre, float widthOct)
    {
        const float d = std::log2 (f / centre);
        const float s = juce::jmax (0.05f, widthOct * 0.5f);
        return std::exp (-0.5f * (d / s) * (d / s));
    }
}

// ---------- AirLookAndFeel ----------

AirLookAndFeel::AirLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff20242c));
    setColour (juce::ComboBox::textColourId,       juce::Colour (colText));
    setColour (juce::ComboBox::outlineColourId,    juce::Colour (colTrack));
    setColour (juce::ComboBox::arrowColourId,      juce::Colour (colAccent));
    setColour (juce::ToggleButton::textColourId,   juce::Colour (colText));
    setColour (juce::ToggleButton::tickColourId,   juce::Colour (colAccent));
    setColour (juce::Slider::textBoxTextColourId,       juce::Colour (colText));
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff20242c));
    setColour (juce::Slider::textBoxOutlineColourId,    juce::Colour (colTrack));
}

void AirLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float startAngle, float endAngle,
                                       juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    const float size   = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto  centre = bounds.getCentre();
    const float radius = size * 0.5f;
    const float arcR   = radius - 3.0f;

    g.setColour (juce::Colour (colKnob));
    g.fillEllipse (centre.x - radius, centre.y - radius, size, size);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (colTrack));
    g.strokePath (track, juce::PathStrokeType (3.0f));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, sliderPos, true);
    g.setColour (juce::Colour (colAccent));
    g.strokePath (value, juce::PathStrokeType (3.0f));

    const float a = sliderPos;
    g.setColour (juce::Colour (colText));
    g.drawLine (centre.x + radius * 0.35f * std::sin (a), centre.y - radius * 0.35f * std::cos (a),
                centre.x + radius * 0.75f * std::sin (a), centre.y - radius * 0.75f * std::cos (a), 2.5f);
}

// ---------- CurveView ----------

CurveView::CurveView (juce::AudioProcessorValueTreeState& state)
    : apvts (state)
{
    startTimerHz (30);
}

CurveView::~CurveView()
{
    stopTimer();
}

void CurveView::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float w = b.getWidth();
    const float h = b.getHeight();

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    const float depth   = get ("depth");
    const float centre  = get ("centre");
    const float width   = get ("width");
    const float lowCut  = get ("lowcut");
    const float highCut = get ("highcut");
    const bool  autoDet = get ("autodetect") > 0.5f;
    const float maxCut  = 2.0f + 10.0f * depth;

    g.fillAll (juce::Colour (colPanel));

    if (autoDet)
    {
        const float x1 = freqToX (lowCut, w);
        const float x2 = freqToX (highCut, w);
        g.setColour (juce::Colour (0xff222831));
        g.fillRect (juce::Rectangle<float> (x1, 0.0f, x2 - x1, h));
    }

    g.setColour (juce::Colour (0xff2b303a));
    for (float f : { 100.0f, 1000.0f, 10000.0f })
        g.drawVerticalLine (juce::roundToInt (freqToX (f, w)), 0.0f, h);
    g.drawHorizontalLine (juce::roundToInt (dbToY (0.0f, h)), 0.0f, w);

    juce::Path curvePath;
    juce::Path fillPath;
    const int steps = 256;

    fillPath.startNewSubPath (0.0f, dbToY (0.0f, h));

    for (int i = 0; i <= steps; ++i)
    {
        const float x = w * (float) i / (float) steps;
        const float f = xToFreq (x, w);
        const float y = dbToY (-maxCut * bell (f, centre, width), h);

        if (i == 0)
            curvePath.startNewSubPath (x, y);
        else
            curvePath.lineTo (x, y);

        fillPath.lineTo (x, y);
    }

    fillPath.lineTo (w, dbToY (0.0f, h));
    fillPath.closeSubPath();

    g.setColour (juce::Colour (0x55ff7a3d));
    g.fillPath (fillPath);
    g.setColour (juce::Colour (colAccent));
    g.strokePath (curvePath, juce::PathStrokeType (2.0f));

    g.setColour (juce::Colour (0xff8a919c));
    g.setFont (12.0f);
    g.drawText ("Curva de atuação", 8, 6, 160, 16, juce::Justification::left);
}

// ---------- AirSuppressorEditor ----------

AirSuppressorEditor::AirSuppressorEditor (AirSuppressorProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p), curve (p.apvts)
{
    setSize (820, 520);

    addAndMakeVisible (curve);

    presetBox.setLookAndFeel (&lnf);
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
        { "width",       "Width" },
        { "centre",      "Centre" },
        { "lowcut",      "Low Cut" },
        { "highcut",     "High Cut" },
        { "mix",         "Mix" },
        { "trim",        "Trim" }
    };

    for (const auto& d : defs)
    {
        auto knob = std::make_unique<Knob>();

        knob->slider.setLookAndFeel (&lnf);
        knob->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);

        knob->label.setText (d.text, juce::dontSendNotification);
        knob->label.setJustificationType (juce::Justification::centred);
        knob->label.setColour (juce::Label::textColourId, juce::Colour (colText));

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
    {
        b->setLookAndFeel (&lnf);
        addAndMakeVisible (*b);
    }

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
    g.fillAll (juce::Colour (colBackground));
}

void AirSuppressorEditor::resized()
{
    auto area = getLocalBounds().reduced (10);

    auto top = area.removeFromTop (34);
    presetBox.setBounds (top.removeFromLeft (220));

    auto bottom = area.removeFromBottom (34);
    const int bw = bottom.getWidth() / 3;
    smartButton.setBounds (bottom.removeFromLeft (bw));
    midSideButton.setBounds (bottom.removeFromLeft (bw));
    deltaButton.setBounds (bottom);

    area.removeFromTop (10);

    auto left = area.removeFromLeft (160);
    area.removeFromLeft (10);
    auto middle = area.removeFromLeft (170);
    area.removeFromLeft (10);
    auto right = area;

    const int curveH = right.getHeight() * 3 / 5;
    curve.setBounds (right.removeFromTop (curveH));
    right.removeFromTop (10);

    auto place = [] (auto& k, juce::Rectangle<int> cell)
    {
        k.label.setBounds (cell.removeFromTop (18));
        k.slider.setBounds (cell.reduced (2));
    };

    // Coluna da esquerda: Depth, Selectivity, Sensitivity.
    const int leftCell = left.getHeight() / 3;
    for (int i = 0; i < 3; ++i)
        place (*knobs[(size_t) i],
               juce::Rectangle<int> (left.getX(), left.getY() + i * leftCell, left.getWidth(), leftCell));

    // Coluna do meio: Attack, Release, Width, Centre.
    const int midCell = middle.getHeight() / 4;
    for (int i = 0; i < 4; ++i)
        place (*knobs[(size_t) (3 + i)],
               juce::Rectangle<int> (middle.getX(), middle.getY() + i * midCell, middle.getWidth(), midCell));

    // Faixa inferior à direita: Low Cut, High Cut, Mix, Trim.
    const int rowCell = right.getWidth() / 4;
    for (int i = 0; i < 4; ++i)
        place (*knobs[(size_t) (7 + i)],
               juce::Rectangle<int> (right.getX() + i * rowCell, right.getY(), rowCell, right.getHeight()));
}
