#pragma once

#include "JuceHeader.h"
#include "RNBO.h"
#include "RNBO_JuceAudioProcessor.h"

// Knob che si muove a scatti (step = 0 significa movimento continuo)
class SteppedKnob : public juce::Slider
{
public:
    double step = 0.0;

    double snapValue (double value, DragMode) override
    {
        if (step <= 0.0)
            return value;

        return getMinimum() + step * std::round ((value - getMinimum()) / step);
    }
};

// Stile: knob neri con arco rosso scuro luminoso
class DarkLook : public juce::LookAndFeel_V4
{
public:
    DarkLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float position, float startAngle, float endAngle,
                           juce::Slider&) override;
};

class CustomAudioEditor : public juce::AudioProcessorEditor
{
public:
    CustomAudioEditor (RNBO::JuceAudioProcessor* const p, RNBO::CoreObject& rnboObject);
    ~CustomAudioEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // L'ordine conta: stile, poi controlli, poi collegamenti ai parametri
    DarkLook _look;

    SteppedKnob _wave, _transpose, _cutoff, _resonance;
    juce::Label _waveLabel, _transposeLabel, _cutoffLabel, _resonanceLabel;
    juce::TextButton _filter, _slope;

    juce::SliderParameterAttachment _waveAtt, _transposeAtt, _cutoffAtt, _resonanceAtt;
    juce::ButtonParameterAttachment _filterAtt, _slopeAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CustomAudioEditor)
};
