#include "PluginEditor.h"

namespace
{
    const juce::Colour kBackground { 0xff141218 };   // near-black violet
    const juce::Colour kPanel      { 0xff1e1b24 };
    const juce::Colour kText       { 0xffd8d4e0 };

    const juce::Colour kAccents[4] =
    {
        juce::Colour (0xffd9a441),   // A — brass/amber
        juce::Colour (0xff4fb8a8),   // B — teal
        juce::Colour (0xffc4553d),   // C — rust
        juce::Colour (0xff9a6fd0),   // D — violet
    };

    constexpr int kWidth  = 1000;
    constexpr int kHeight = 748;
}

EphemerisEditor::EphemerisEditor (EphemerisProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    // --- Global bar ------------------------------------------------------
    setupCombo (root,      "root",   "ROOT");
    setupCombo (scale,     "scale",  "SCALE");
    setupCombo (degreePin, "degree", "DEGREE PIN");

    // --- Agent columns ---------------------------------------------------
    static const char* prefixes[] = { "A_", "B_", "C_", "D_" };
    static const char* names[]    = { "AGENT A", "AGENT B", "AGENT C", "AGENT D" };

    for (int i = 0; i < EphemerisProcessor::numAgents; ++i)
    {
        auto& c = cols[i];
        const juce::String pre = prefixes[i];
        c.accent = kAccents[i];

        c.onButton.setButtonText (names[i]);
        c.onButton.setColour (juce::ToggleButton::textColourId, c.accent);
        c.onButton.setColour (juce::ToggleButton::tickColourId, c.accent);
        addAndMakeVisible (c.onButton);
        c.onAtt = std::make_unique<ButtonAtt> (proc.apvts, pre + "enabled",
                                               c.onButton);

        setupCombo (c.division, pre + "division", "DIV");
        setupKnob  (c.density,   pre + "density",   "DENSITY",  c.accent);
        setupKnob  (c.gate,      pre + "gate",      "GATE",     c.accent);
        setupKnob  (c.range,     pre + "range",     "RANGE",    c.accent);
        setupKnob  (c.octave,    pre + "octave",    "OCTAVE",   c.accent);
        setupKnob  (c.velocity,  pre + "velocity",  "VEL",      c.accent);
        setupKnob  (c.velRandom, pre + "velrandom", "VEL RND",  c.accent);
        setupKnob  (c.poly,      pre + "poly",      "POLY",     c.accent);

        setupCombo (c.source, pre + "relsource", "LISTENS TO");
        setupCombo (c.mode,   pre + "relmode",   "MODE");
        setupKnob  (c.intensity, pre + "relintensity", "INTENSITY", c.accent);
        setupKnob  (c.offset,    pre + "reloffset",    "OFFSET",    c.accent);
    }

    setSize (kWidth, kHeight);
}

void EphemerisEditor::setupKnob (Knob& k, const juce::String& paramID,
                                 const juce::String& text, juce::Colour accent)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 58, 14);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    k.slider.setColour (juce::Slider::rotarySliderOutlineColourId,
                        accent.withAlpha (0.25f));
    k.slider.setColour (juce::Slider::thumbColourId, accent.brighter());
    k.slider.setColour (juce::Slider::textBoxTextColourId, kText);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId,
                        juce::Colours::transparentBlack);
    addAndMakeVisible (k.slider);

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    k.label.setColour (juce::Label::textColourId, kText.withAlpha (0.7f));
    addAndMakeVisible (k.label);

    k.att = std::make_unique<SliderAtt> (proc.apvts, paramID, k.slider);
}

void EphemerisEditor::setupCombo (Combo& c, const juce::String& paramID,
                                  const juce::String& text)
{
    // Populate from the parameter's own choice list — single source of truth.
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (
                      proc.apvts.getParameter (paramID)))
    {
        int id = 1;
        for (auto& choice : p->choices)
            c.box.addItem (choice, id++);
    }

    c.box.setColour (juce::ComboBox::backgroundColourId, kPanel);
    c.box.setColour (juce::ComboBox::textColourId, kText);
    c.box.setColour (juce::ComboBox::outlineColourId, kText.withAlpha (0.15f));
    c.box.setColour (juce::ComboBox::arrowColourId, kText.withAlpha (0.6f));
    addAndMakeVisible (c.box);

    c.label.setText (text, juce::dontSendNotification);
    c.label.setJustificationType (juce::Justification::centred);
    c.label.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    c.label.setColour (juce::Label::textColourId, kText.withAlpha (0.7f));
    addAndMakeVisible (c.label);

    c.att = std::make_unique<ComboAtt> (proc.apvts, paramID, c.box);
}

// ---------------------------------------------------------------------------

void EphemerisEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBackground);

    // Title
    g.setColour (kText);
    g.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    g.drawText ("E P H E M E R I S", 20, 12, 300, 28,
                juce::Justification::centredLeft);

    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.setColour (kText.withAlpha (0.45f));
    g.drawText ("generative midi quartet", 22, 38, 300, 16,
                juce::Justification::centredLeft);

    // Column panels
    auto area = getLocalBounds().reduced (12).withTrimmedTop (96);
    const int colW = area.getWidth() / 4;
    for (int i = 0; i < 4; ++i)
    {
        auto r = area.removeFromLeft (colW).reduced (5).toFloat();
        g.setColour (kPanel);
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (kAccents[i].withAlpha (0.35f));
        g.drawRoundedRectangle (r, 10.0f, 1.2f);

        // Relationship section divider
        const float divY = r.getY() + 424.0f;
        g.setColour (kAccents[i].withAlpha (0.2f));
        g.drawLine (r.getX() + 12, divY, r.getRight() - 12, divY, 1.0f);
    }
}

void EphemerisEditor::layoutColumn (AgentColumn& c, juce::Rectangle<int> area)
{
    area = area.reduced (12, 10);

    c.onButton.setBounds (area.removeFromTop (26));
    area.removeFromTop (4);

    // Division combo
    {
        auto row = area.removeFromTop (40);
        c.division.label.setBounds (row.removeFromTop (14));
        c.division.box.setBounds (row.reduced (24, 2));
    }
    area.removeFromTop (6);

    // Knob grid 3 x 2
    auto knobRow = [&area] (int h) { return area.removeFromTop (h); };
    Knob* grid[2][3] = { { &c.density, &c.gate,     &c.range },
                         { &c.octave,  &c.velocity, &c.velRandom } };

    for (int rIdx = 0; rIdx < 2; ++rIdx)
    {
        auto row = knobRow (110);
        const int w = row.getWidth() / 3;
        for (int k = 0; k < 3; ++k)
        {
            auto cell = row.removeFromLeft (w);
            grid[rIdx][k]->label.setBounds (cell.removeFromTop (13));
            grid[rIdx][k]->slider.setBounds (cell.reduced (2));
        }
    }

    // Third row: POLY, centered
    {
        auto row = knobRow (108);
        const int w = row.getWidth() / 3;
        auto cell = row.withSizeKeepingCentre (w, row.getHeight());
        c.poly.label.setBounds (cell.removeFromTop (13));
        c.poly.slider.setBounds (cell.reduced (2));
    }

    area.removeFromTop (14);   // divider space

    // Relationship: two combos, then two knobs
    {
        auto row = area.removeFromTop (40);
        const int half = row.getWidth() / 2;
        auto l = row.removeFromLeft (half);
        c.source.label.setBounds (l.removeFromTop (14));
        c.source.box.setBounds (l.reduced (8, 2));
        c.mode.label.setBounds (row.removeFromTop (14));
        c.mode.box.setBounds (row.reduced (8, 2));
    }
    area.removeFromTop (4);
    {
        auto row = area.removeFromTop (110);
        const int half = row.getWidth() / 2;
        auto l = row.removeFromLeft (half);
        c.intensity.label.setBounds (l.removeFromTop (13));
        c.intensity.slider.setBounds (l.reduced (6));
        c.offset.label.setBounds (row.removeFromTop (13));
        c.offset.slider.setBounds (row.reduced (6));
    }
}

void EphemerisEditor::resized()
{
    auto bounds = getLocalBounds().reduced (12);

    // Global bar: right side of the title area
    auto top = bounds.removeFromTop (84);
    top.removeFromLeft (320);                       // title zone
    const int gw = 150;
    auto gArea = top.removeFromRight (gw * 3 + 20).reduced (0, 14);

    auto place = [&gArea] (Combo& c, int w)
    {
        auto cell = gArea.removeFromLeft (w);
        c.label.setBounds (cell.removeFromTop (14));
        c.box.setBounds (cell.reduced (10, 4));
    };
    place (root, gw);
    place (scale, gw);
    place (degreePin, gw + 20);

    // Agent columns
    auto area = getLocalBounds().reduced (12).withTrimmedTop (96);
    const int colW = area.getWidth() / 4;
    for (int i = 0; i < EphemerisProcessor::numAgents; ++i)
        layoutColumn (cols[i], area.removeFromLeft (colW).reduced (5));
}

// ---------------------------------------------------------------------------
// Processor's editor factory lives here now.
// ---------------------------------------------------------------------------
juce::AudioProcessorEditor* EphemerisProcessor::createEditor()
{
    return new EphemerisEditor (*this);
}
