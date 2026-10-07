#include "EphemerisLookAndFeel.h"

using namespace ephemeris::ui;

namespace ephemeris::ui
{
    juce::Font engraved (float size, bool bold)
    {
        // Baskerville ships with macOS; JUCE falls back to the default serif
        // elsewhere. Wide tracking gives the engraved-plate feel.
        auto f = juce::Font (juce::FontOptions ("Baskerville", size,
                                                bold ? juce::Font::bold
                                                     : juce::Font::plain));
        return f.withExtraKerningFactor (0.14f);
    }
}

EphemerisLookAndFeel::EphemerisLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, surface);
    setColour (juce::PopupMenu::backgroundColourId, surface);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, brassDark.withAlpha (0.45f));
    setColour (juce::PopupMenu::highlightedTextColourId, brassLight);
    setColour (juce::Slider::textBoxTextColourId, ink.withAlpha (0.85f));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
}

// ---------------------------------------------------------------------------
// Rotary: LED-ring encoder
// ---------------------------------------------------------------------------
void EphemerisLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                             float pos, float startAngle, float endAngle,
                                             juce::Slider& s)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h)
                            .reduced (2.0f);
    const float size   = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto  centre = bounds.getCentre();
    const float rOuter = size * 0.5f;
    const float rRing  = rOuter * 0.80f;
    const float rCap   = rOuter * 0.46f;

    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);

    // Bezel
    g.setColour (surfaceDeep);
    g.fillEllipse (centre.x - rOuter, centre.y - rOuter, rOuter * 2, rOuter * 2);
    g.setColour (brassDark.withAlpha (0.9f));
    g.drawEllipse (centre.x - rOuter, centre.y - rOuter, rOuter * 2, rOuter * 2, 1.3f);

    // LED ring
    const int   leds     = size > 70.0f ? 36 : 24;
    const float dotR     = juce::jmax (1.2f, rOuter * 0.055f);
    const float litUpTo  = pos;

    for (int i = 0; i < leds; ++i)
    {
        const float t     = (float) i / (float) (leds - 1);
        const float angle = startAngle + t * (endAngle - startAngle);
        const float lx    = centre.x + rRing * std::sin (angle);
        const float ly    = centre.y - rRing * std::cos (angle);

        if (t <= litUpTo + 0.0001f)
        {
            // brighter toward the current value: the ring reads as a gauge
            const float a = 0.45f + 0.55f * (t / juce::jmax (litUpTo, 0.001f));
            g.setColour (accent.withAlpha (juce::jlimit (0.3f, 1.0f, a)));
            g.fillEllipse (lx - dotR, ly - dotR, dotR * 2, dotR * 2);
        }
        else
        {
            g.setColour (brassEngr.withAlpha (0.8f));
            const float d = dotR * 0.7f;
            g.fillEllipse (lx - d, ly - d, d * 2, d * 2);
        }
    }

    // Brass cap
    {
        juce::ColourGradient grad (brassLight, centre.x - rCap * 0.6f, centre.y - rCap * 0.7f,
                                   brassDark,  centre.x + rCap * 0.8f, centre.y + rCap * 0.9f,
                                   false);
        g.setGradientFill (grad);
        g.fillEllipse (centre.x - rCap, centre.y - rCap, rCap * 2, rCap * 2);
        g.setColour (brassEngr.withAlpha (0.6f));
        g.drawEllipse (centre.x - rCap, centre.y - rCap, rCap * 2, rCap * 2, 0.8f);
    }

    // Pointer
    {
        const float angle = startAngle + pos * (endAngle - startAngle);
        const float inner = rCap * 0.15f, outer = rCap * 0.88f;
        juce::Line<float> l (centre.x + inner * std::sin (angle), centre.y - inner * std::cos (angle),
                             centre.x + outer * std::sin (angle), centre.y - outer * std::cos (angle));
        g.setColour (surfaceDeep);
        g.drawLine (l, juce::jmax (1.6f, rCap * 0.16f));
    }

    // Focus glow when being dragged
    if (s.isMouseButtonDown())
    {
        g.setColour (accent.withAlpha (0.10f));
        g.fillEllipse (centre.x - rOuter - 4, centre.y - rOuter - 4, (rOuter + 4) * 2, (rOuter + 4) * 2);
    }
}

// ---------------------------------------------------------------------------
// Combo: brass bezel selector
// ---------------------------------------------------------------------------
void EphemerisLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool,
                                         int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    const float corner = r.getHeight() * 0.5f;

    g.setColour (surfaceDeep);
    g.fillRoundedRectangle (r, corner);
    g.setColour (box.hasKeyboardFocus (true) ? brass : brassDark);
    g.drawRoundedRectangle (r, corner, 1.0f);

    // tiny brass caret
    const float cx = r.getRight() - h * 0.55f, cy = r.getCentreY();
    juce::Path p;
    p.addTriangle (cx - 3.0f, cy - 1.5f, cx + 3.0f, cy - 1.5f, cx, cy + 2.5f);
    g.setColour (brass.withAlpha (0.85f));
    g.fillPath (p);
}

void EphemerisLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 0, box.getWidth() - 8 - box.getHeight(), box.getHeight());
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
    label.setColour (juce::Label::textColourId, ink);
}

juce::Font EphemerisLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return engraved (juce::jmin (13.0f, (float) box.getHeight() * 0.62f));
}

juce::Font EphemerisLookAndFeel::getPopupMenuFont()
{
    return engraved (13.0f);
}

juce::Font EphemerisLookAndFeel::getLabelFont (juce::Label& l)
{
    return l.getFont();
}

void EphemerisLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (surface);
    g.setColour (brassDark.withAlpha (0.7f));
    g.drawRect (0, 0, w, h, 1);
}

// ---------------------------------------------------------------------------
// Toggle: engraved pill, brass fill when on
// ---------------------------------------------------------------------------
void EphemerisLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                                             bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const auto tick = b.findColour (juce::ToggleButton::tickColourId);
    const float corner = r.getHeight() * 0.5f;

    g.setColour (on ? tick.withAlpha (0.18f) : surfaceDeep);
    g.fillRoundedRectangle (r, corner);
    g.setColour (on ? tick : (highlighted ? brass : brassDark));
    g.drawRoundedRectangle (r, corner, 1.0f);

    // indicator lamp
    const float lr = r.getHeight() * 0.22f;
    const float lx = r.getX() + r.getHeight() * 0.5f, ly = r.getCentreY();
    g.setColour (on ? tick : brassEngr);
    g.fillEllipse (lx - lr, ly - lr, lr * 2, lr * 2);

    g.setColour (on ? ink : ink.withAlpha (0.55f));
    g.setFont (engraved (juce::jmin (13.0f, r.getHeight() * 0.6f)));
    g.drawText (b.getButtonText().toLowerCase(),
                r.withTrimmedLeft (r.getHeight()).toNearestInt(),
                juce::Justification::centredLeft);
}

void EphemerisLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& l)
{
    g.setColour (l.findColour (juce::Label::textColourId));
    g.setFont (l.getFont());
    g.drawFittedText (l.getText().toLowerCase(), l.getLocalBounds(),
                      l.getJustificationType(), 1);
}

// ---------------------------------------------------------------------------
// Surface
// ---------------------------------------------------------------------------
void EphemerisLookAndFeel::paintSurface (juce::Graphics& g, juce::Rectangle<int> bounds)
{
    // Walnut frame
    {
        juce::ColourGradient grad (wood, 0, (float) bounds.getY(),
                                   woodDeep, 0, (float) bounds.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRect (bounds);
    }

    // Opaline surface
    auto inner = bounds.reduced (10).toFloat();
    {
        juce::ColourGradient grad (juce::Colour (0xff1c1724),
                                   inner.getX() + inner.getWidth() * 0.42f,
                                   inner.getY() + inner.getHeight() * 0.40f,
                                   surfaceDeep, inner.getRight(), inner.getBottom(), true);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (inner, 18.0f);
        g.setColour (brassDark);
        g.drawRoundedRectangle (inner, 18.0f, 1.2f);
    }

    // Engraved star chart (deterministic)
    juce::Random rng (11);
    g.setColour (brassEngr);
    for (int i = 0; i < 120; ++i)
    {
        const float x = inner.getX() + 20 + rng.nextFloat() * (inner.getWidth()  - 40);
        const float y = inner.getY() + 20 + rng.nextFloat() * (inner.getHeight() - 40);
        const float r = 0.5f + rng.nextFloat() * 0.9f;
        g.setColour (brassEngr.withAlpha (0.35f + rng.nextFloat() * 0.55f));
        g.fillEllipse (x - r, y - r, r * 2, r * 2);
    }
}
