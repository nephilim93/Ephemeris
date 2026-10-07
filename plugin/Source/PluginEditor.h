#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "EphemerisLookAndFeel.h"
#include "OrbitView.h"
#include "MotivusView.h"

// ---------------------------------------------------------------------------
// EPHEMERIS editor — the orrery.
//   top   : OrbitView (sun, orbits, spheres, constellation lines)
//   bottom: focus band — the focused sphere's controls. One set of widgets,
//           re-attached to a different agent's parameters on focus change.
// ---------------------------------------------------------------------------

class EphemerisEditor : public juce::AudioProcessorEditor
{
public:
    explicit EphemerisEditor (EphemerisProcessor&);
    ~EphemerisEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS     = juce::AudioProcessorValueTreeState;
    using SliderAtt = APVTS::SliderAttachment;
    using ComboAtt  = APVTS::ComboBoxAttachment;
    using ButtonAtt = APVTS::ButtonAttachment;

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

    void makeKnob  (Knob&, const juce::String& text);
    void makeCombo (Combo&, const juce::String& text);
    void attachKnob  (Knob&, const juce::String& paramID);
    void attachCombo (Combo&, const juce::String& paramID);

    void focusAgent (int agent);      // rebinds the band
    void tintBand (juce::Colour);

    EphemerisProcessor& proc;
    EphemerisLookAndFeel lnf;

    OrbitView   orbit;
    MotivusView motivus;

    // global
    Combo root, scale, loop;

    // band: identity
    juce::ToggleButton onButton;
    std::unique_ptr<ButtonAtt> onAtt;
    Combo division, chord, inversion;
    juce::ToggleButton seventhButton;
    std::unique_ptr<ButtonAtt> seventhAtt;

    // band: nine encoders (two staggered baselines)
    Knob density, gate, range, octave, velocity, velRandom, poly, overlap, lfoDepth, vary;
    Combo lfoRate;

    // band: relationship
    Combo source, mode;
    Knob  intensity, offset;

    int focused = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EphemerisEditor)
};
