#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// ---------------------------------------------------------------------------
// EPHEMERIS materials.
//   surface  — opaline black with a warm violet undertone
//   brass    — the only structural colour: bezels, caps, engraving, type
//   accents  — the four agent hues, the only saturated colour on the panel
//
// Rotary sliders render as arc-style LED-ring encoders: a brass cap with a
// pointer, ringed by discrete LEDs that light up to the current value in the
// slider's accent colour (rotarySliderFillColourId).
// ---------------------------------------------------------------------------

namespace ephemeris::ui
{
    inline const juce::Colour surface     { 0xff17131d };
    inline const juce::Colour surfaceDeep { 0xff0d0a11 };
    inline const juce::Colour brass       { 0xffc9a45c };
    inline const juce::Colour brassLight  { 0xffe2c07a };
    inline const juce::Colour brassDark   { 0xff7a6338 };
    inline const juce::Colour brassEngr   { 0xff3d3223 };
    inline const juce::Colour ink         { 0xffd9cfb8 };
    inline const juce::Colour wood        { 0xff3a2a1f };
    inline const juce::Colour woodDeep    { 0xff22160f };

    inline const juce::Colour agentColour[4] =
    {
        juce::Colour (0xffd9a441),   // A — brass/amber
        juce::Colour (0xff4fb8a8),   // B — teal
        juce::Colour (0xffc4553d),   // C — rust
        juce::Colour (0xff9a6fd0),   // D — violet
    };

    // Engraved type: one serif face, lowercase, wide-tracked.
    juce::Font engraved (float size, bool bold = false);
}

class EphemerisLookAndFeel : public juce::LookAndFeel_V4
{
public:
    EphemerisLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int w, int h, bool isDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;

    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool highlighted, bool down) override;

    void drawLabel (juce::Graphics&, juce::Label&) override;

    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;

    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;

    // Paints the panel: wood frame, opaline surface, engraved star chart.
    static void paintSurface (juce::Graphics&, juce::Rectangle<int> bounds);
};
