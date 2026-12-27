#include "CustomAudioEditor.h"

namespace
{
    const juce::Colour background { 0xff0c0c0e };
    const juce::Colour knobBlack  { 0xff050506 };
    const juce::Colour rim        { 0xff2a2a2f };
    const juce::Colour darkRed    { 0xff9e1220 };
    const juce::Colour textColour { 0xffc9c6c4 };

    juce::RangedAudioParameter& findParameter (RNBO::JuceAudioProcessor* p, const juce::String& name)
    {
        for (auto* param : p->getParameters())
            if (param->getName (128) == name)
                return static_cast<juce::RangedAudioParameter&> (*param);

        // Succede solo se rinomini un param nella patch
        jassertfalse;
        throw std::runtime_error ("Parametro non trovato: " + name.toStdString());
    }
}

DarkLook::DarkLook()
{
    setColour (juce::Slider::textBoxTextColourId, textColour);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, textColour);
    setColour (juce::TextButton::buttonColourId, knobBlack);
    setColour (juce::TextButton::buttonOnColourId, darkRed);
    setColour (juce::TextButton::textColourOffId, textColour);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ComboBox::outlineColourId, rim);
}

void DarkLook::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                 float position, float startAngle, float endAngle,
                                 juce::Slider& slider)
{
    auto area = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (10.0f);
    const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto centre = area.getCentre();
    const auto angle  = startAngle + position * (endAngle - startAngle);

    // Se il range è bipolare (Transpose) l'arco parte dal centro
    const bool bipolar = slider.getMinimum() < 0.0;
    const auto from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;

    auto arc = [&] (float a, float b)
    {
        juce::Path path;
        path.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, a, b, true);
        return path;
    };

    auto stroke = [&] (const juce::Path& path, juce::Colour colour, float thickness)
    {
        g.setColour (colour);
        g.strokePath (path, juce::PathStrokeType (thickness, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    };

    stroke (arc (startAngle, endAngle), rim, 4.0f);

    // Bagliore: tre tratti larghi e trasparenti sotto quello pieno
    const auto lit = arc (juce::jmin (from, angle), juce::jmax (from, angle));
    stroke (lit, darkRed.withAlpha (0.12f), 16.0f);
    stroke (lit, darkRed.withAlpha (0.22f), 11.0f);
    stroke (lit, darkRed.withAlpha (0.45f), 7.0f);
    stroke (lit, darkRed.brighter (0.25f), 4.0f);

    // Corpo nero del knob
    const auto body = juce::Rectangle<float> (radius * 1.55f, radius * 1.55f).withCentre (centre);
    g.setColour (knobBlack);
    g.fillEllipse (body);
    g.setColour (rim);
    g.drawEllipse (body, 1.5f);

    // Indicatore
    juce::Path pointer;
    pointer.addRoundedRectangle (-2.0f, -radius * 0.70f, 4.0f, radius * 0.35f, 2.0f);
    g.setColour (darkRed.brighter (0.5f));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

CustomAudioEditor::CustomAudioEditor (RNBO::JuceAudioProcessor* const p, RNBO::CoreObject&)
    : AudioProcessorEditor (p)
    , _waveAtt      (findParameter (p, "selection"),  _wave)
    , _transposeAtt (findParameter (p, "transpose"),  _transpose)
    , _cutoffAtt    (findParameter (p, "cutoff1"),    _cutoff)
    , _resonanceAtt (findParameter (p, "risonance1"), _resonance)
    , _filterAtt    (findParameter (p, "seq"),        _filter)
    , _slopeAtt     (findParameter (p, "sel_12_24"),  _slope)
{
    setLookAndFeel (&_look);

    auto setup = [this] (SteppedKnob& knob, juce::Label& label, const char* name)
    {
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 100, 22);
        label.setText (name, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (knob);
        addAndMakeVisible (label);
    };

    setup (_wave,      _waveLabel,      "Onda");
    setup (_transpose, _transposeLabel, "Transpose");
    setup (_cutoff,    _cutoffLabel,    "Cutoff");
    setup (_resonance, _resonanceLabel, "Risonanza");

    _wave.step = 1.0;
    _transpose.step = 12.0;

    _wave.textFromValueFunction = [] (double v)
    {
        const char* names[] = { "Sinusoide", "Triangolo", "Dente di sega", "Quadra" };
        return juce::String (names[juce::jlimit (0, 3, (int) v)]);
    };
    _transpose.textFromValueFunction = [] (double v)
    {
        const int n = juce::roundToInt (v);
        return (n > 0 ? "+" : "") + juce::String (n);
    };
    _cutoff.textFromValueFunction    = [] (double v) { return juce::String (juce::roundToInt (v)) + " Hz"; };
    _resonance.textFromValueFunction = [] (double v) { return juce::String (v, 2); };

    for (auto* knob : { &_wave, &_transpose, &_cutoff, &_resonance })
        knob->updateText();

    for (auto* button : { &_filter, &_slope })
    {
        button->setClickingTogglesState (true);
        addAndMakeVisible (button);
    }

    _filter.onStateChange = [this] { _filter.setButtonText (_filter.getToggleState() ? "Filtro acceso" : "Filtro spento"); };
    _slope.onStateChange  = [this] { _slope.setButtonText (_slope.getToggleState() ? "24 dB/ott" : "12 dB/ott"); };
    _filter.onStateChange();
    _slope.onStateChange();

    setSize (640, 300);
}

CustomAudioEditor::~CustomAudioEditor()
{
    setLookAndFeel (nullptr);
}

void CustomAudioEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
}

void CustomAudioEditor::resized()
{
    auto area = getLocalBounds().reduced (20);

    auto buttons = area.removeFromBottom (36).withSizeKeepingCentre (340, 36);
    _filter.setBounds (buttons.removeFromLeft (160));
    _slope.setBounds (buttons.removeFromRight (160));
    area.removeFromBottom (16);

    const int columnWidth = area.getWidth() / 4;

    auto place = [&] (SteppedKnob& knob, juce::Label& label)
    {
        auto column = area.removeFromLeft (columnWidth);
        label.setBounds (column.removeFromTop (28));
        knob.setBounds (column);
    };

    place (_wave, _waveLabel);
    place (_transpose, _transposeLabel);
    place (_cutoff, _cutoffLabel);
    place (_resonance, _resonanceLabel);
}
