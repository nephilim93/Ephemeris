#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// ---------------------------------------------------------------------------
// EPHEMERIS editor — first custom UI.
// Layout: global bar (Root / Scale / Degree Pin) + four agent columns.
// Every control attaches to APVTS; the UI owns no state of its own.
// ---------------------------------------------------------------------------

class EphemerisEditor : public juce::AudioProcessorEditor
{
public:
    explicit EphemerisEditor (EphemerisProcessor&);
    ~EphemerisEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS      = juce::AudioProcessorValueTreeState;
    using SliderAtt  = APVTS::SliderAttachment;
    using ComboAtt   = APVTS::ComboBoxAttachment;
    using ButtonAtt  = APVTS::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<SliderAtt> att;
    };

    struct Combo
    {
        juce::ComboBox box;
        juce::Label    label;
        std::unique_ptr<ComboAtt> att;
    };

    struct AgentColumn
    {
        juce::ToggleButton onButton;
        std::unique_ptr<ButtonAtt> onAtt;

        Combo division;
        Combo chord, inversion;
        juce::ToggleButton seventhButton;
        std::unique_ptr<ButtonAtt> seventhAtt;

        Knob  density, gate, range, octave, velocity, velRandom, poly;

        Combo source, mode;
        Knob  intensity, offset;

        juce::Colour accent;
    };

    void setupKnob  (Knob&, const juce::String& paramID, const juce::String& text,
                     juce::Colour accent);
    void setupCombo (Combo&, const juce::String& paramID, const juce::String& text);
    void layoutColumn (AgentColumn&, juce::Rectangle<int> area);

    EphemerisProcessor& proc;

    Combo root, scale, degreePin;
    AgentColumn cols[EphemerisProcessor::numAgents];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EphemerisEditor)
};
