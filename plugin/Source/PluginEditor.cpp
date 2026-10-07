#include "PluginEditor.h"

using namespace ephemeris::ui;

namespace
{
    constexpr int kWidth  = 1080;
    constexpr int kHeight = 740;
    constexpr int kBandH  = 200;
    const char* kPrefix[] = { "A_", "B_", "C_", "D_" };
    const char* kNames[]  = { "agent a", "agent b", "agent c", "agent d" };
}

EphemerisEditor::EphemerisEditor (EphemerisProcessor& p)
    : AudioProcessorEditor (p), proc (p), orbit (p), motivus (p)
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (orbit);
    addAndMakeVisible (motivus);
    orbit.onFocusChanged = [this] (int a) { focusAgent (a); };

    // Global (the key) — attached once
    makeCombo (root,  "root");
    makeCombo (scale, "scale");
    makeCombo (loop,  "loop");
    attachCombo (root,  "root");
    attachCombo (scale, "scale");
    attachCombo (loop,  "loop");

    // Band widgets — created once, attached per focus
    addAndMakeVisible (onButton);
    addAndMakeVisible (seventhButton);
    seventhButton.setButtonText ("7th");

    makeCombo (division,  "div");
    makeCombo (chord,     "chord");
    makeCombo (inversion, "inv");
    makeCombo (lfoRate,   "lfo rate");
    makeCombo (source,    "listens to");
    makeCombo (mode,      "mode");

    makeKnob (density,   "density");
    makeKnob (gate,      "gate");
    makeKnob (range,     "range");
    makeKnob (octave,    "octave");
    makeKnob (velocity,  "velocity");
    makeKnob (velRandom, "vel rnd");
    makeKnob (poly,      "poly");
    makeKnob (overlap,   "overlap");
    makeKnob (lfoDepth,  "vel lfo");
    makeKnob (vary,      "vary");
    makeKnob (intensity, "intensity");
    makeKnob (offset,    "offset");

    focusAgent (juce::jlimit (0, 3, proc.focusedAgent));

    setSize (kWidth, kHeight);
}

EphemerisEditor::~EphemerisEditor()
{
    setLookAndFeel (nullptr);
}

// ---------------------------------------------------------------------------
// Widget factories
// ---------------------------------------------------------------------------
void EphemerisEditor::makeKnob (Knob& k, const juce::String& text)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 13);
    addAndMakeVisible (k.slider);

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (engraved (10.5f));
    k.label.setColour (juce::Label::textColourId, brassDark);
    addAndMakeVisible (k.label);
}

void EphemerisEditor::makeCombo (Combo& c, const juce::String& text)
{
    addAndMakeVisible (c.box);
    c.label.setText (text, juce::dontSendNotification);
    c.label.setJustificationType (juce::Justification::centred);
    c.label.setFont (engraved (10.5f));
    c.label.setColour (juce::Label::textColourId, brassDark);
    addAndMakeVisible (c.label);
}

void EphemerisEditor::attachKnob (Knob& k, const juce::String& paramID)
{
    k.att.reset();
    k.att = std::make_unique<SliderAtt> (proc.apvts, paramID, k.slider);
}

void EphemerisEditor::attachCombo (Combo& c, const juce::String& paramID)
{
    c.att.reset();
    c.box.clear (juce::dontSendNotification);
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (paramID)))
    {
        int id = 1;
        for (auto& ch : p->choices) c.box.addItem (ch, id++);
    }
    c.att = std::make_unique<ComboAtt> (proc.apvts, paramID, c.box);
}

// ---------------------------------------------------------------------------
// Focus
// ---------------------------------------------------------------------------
void EphemerisEditor::tintBand (juce::Colour accent)
{
    Knob* knobs[] = { &density, &gate, &range, &octave, &velocity, &velRandom,
                      &poly, &overlap, &lfoDepth, &vary, &intensity, &offset };
    for (auto* k : knobs)
        k->slider.setColour (juce::Slider::rotarySliderFillColourId, accent);

    onButton.setColour (juce::ToggleButton::textColourId, accent);
    onButton.setColour (juce::ToggleButton::tickColourId, accent);
    seventhButton.setColour (juce::ToggleButton::textColourId, ink);
    seventhButton.setColour (juce::ToggleButton::tickColourId, accent);
}

void EphemerisEditor::focusAgent (int agent)
{
    agent = juce::jlimit (0, 3, agent);
    if (agent == focused) return;
    focused = agent;
    proc.focusedAgent = agent;

    const juce::String pre = kPrefix[agent];

    onButton.setButtonText (kNames[agent]);
    onAtt.reset();
    onAtt = std::make_unique<ButtonAtt> (proc.apvts, pre + "enabled", onButton);
    seventhAtt.reset();
    seventhAtt = std::make_unique<ButtonAtt> (proc.apvts, pre + "seventh", seventhButton);

    attachCombo (division,  pre + "division");
    attachCombo (chord,     pre + "chord");
    attachCombo (inversion, pre + "inversion");
    attachCombo (lfoRate,   pre + "lforate");
    attachCombo (source,    pre + "relsource");
    attachCombo (mode,      pre + "relmode");

    attachKnob (density,   pre + "density");
    attachKnob (gate,      pre + "gate");
    attachKnob (range,     pre + "range");
    attachKnob (octave,    pre + "octave");
    attachKnob (velocity,  pre + "velocity");
    attachKnob (velRandom, pre + "velrandom");
    attachKnob (poly,      pre + "poly");
    attachKnob (overlap,   pre + "overlap");
    attachKnob (lfoDepth,  pre + "lfodepth");
    attachKnob (vary,      pre + "vary");
    attachKnob (intensity, pre + "relintensity");
    attachKnob (offset,    pre + "reloffset");

    tintBand (agentColour[agent]);
    orbit.repaint();
    repaint();
}

// ---------------------------------------------------------------------------
// Paint / layout
// ---------------------------------------------------------------------------
void EphemerisEditor::paint (juce::Graphics& g)
{
    EphemerisLookAndFeel::paintSurface (g, getLocalBounds());

    // Title (right), hints (left)
    g.setColour (brass);
    g.setFont (engraved (22.0f).withExtraKerningFactor (0.42f));
    g.drawText ("ephemeris", getWidth() - 340, 22, 300, 28, juce::Justification::centredRight);
    g.setColour (brassDark);
    g.setFont (engraved (11.0f).withExtraKerningFactor (0.25f));
    g.drawText (juce::String::fromUTF8 ("generative orrery  \xc2\xb7  four voices"),
                getWidth() - 340, 48, 300, 16, juce::Justification::centredRight);
    g.setFont (engraved (10.5f).withExtraKerningFactor (0.2f));
    g.drawText ("drag a sphere along its orbit to change register", 44, 30, 420, 14,
                juce::Justification::centredLeft);
    g.drawText ("click a sphere to focus it", 44, 46, 420, 14, juce::Justification::centredLeft);

    // Band: engraved separator with the focused agent's accent
    const int bandTop = getHeight() - kBandH - 12;
    const auto acc = agentColour[juce::jlimit (0, 3, focused)];
    g.setColour (brassEngr);
    g.drawLine (30.0f, (float) bandTop, (float) getWidth() - 30.0f, (float) bandTop, 1.0f);
    g.setColour (acc.withAlpha (0.55f));
    g.drawLine (44.0f, (float) bandTop, 180.0f, (float) bandTop, 1.4f);

    // Legend
    const float ly = (float) getHeight() - 22.0f;
    g.setColour (ink.withAlpha (0.6f));
    g.drawLine (44, ly, 70, ly, 1.2f);
    { const float d[] = { 7.0f, 5.0f }; g.drawDashedLine ({ 154, ly, 180, ly }, d, 2, 1.2f); }
    { const float d[] = { 2.0f, 6.0f }; g.drawDashedLine ({ 276, ly, 302, ly }, d, 2, 1.2f); }
    g.setColour (brassDark);
    g.setFont (engraved (10.0f).withExtraKerningFactor (0.25f));
    g.drawText ("follow",   78,  (int) ly - 7, 70, 14, juce::Justification::centredLeft);
    g.drawText ("contrary", 188, (int) ly - 7, 80, 14, juce::Justification::centredLeft);
    g.drawText ("shadow",   310, (int) ly - 7, 70, 14, juce::Justification::centredLeft);
}

void EphemerisEditor::resized()
{
    auto bounds = getLocalBounds();

    // Orbit field
    auto field = bounds.withTrimmedTop (70).withTrimmedBottom (kBandH + 16).reduced (24, 0);
    orbit.setBounds (field);

    // The key: two small selectors under the hints, top-left
    {
        auto k = juce::Rectangle<int> (44, 62, 380, 40);
        auto a = k.removeFromLeft (110);
        root.label.setBounds  (a.removeFromTop (12)); root.box.setBounds  (a.reduced (0, 2));
        k.removeFromLeft (10);
        auto b = k.removeFromLeft (130);
        scale.label.setBounds (b.removeFromTop (12)); scale.box.setBounds (b.reduced (0, 2));
        k.removeFromLeft (10);
        loop.label.setBounds  (k.removeFromTop (12)); loop.box.setBounds  (k.reduced (0, 2));
    }

    // Band
    auto band = bounds.removeFromBottom (kBandH + 12).reduced (44, 0).withTrimmedBottom (34);
    band.removeFromTop (12);

    // identity column
    auto ident = band.removeFromLeft (170);
    onButton.setBounds (ident.removeFromTop (24));
    ident.removeFromTop (6);
    {
        auto row = ident.removeFromTop (38);
        const int w = row.getWidth() / 3;
        auto a = row.removeFromLeft (w); auto b = row.removeFromLeft (w);
        division.label.setBounds  (a.removeFromTop (12)); division.box.setBounds  (a.reduced (2, 1));
        chord.label.setBounds     (b.removeFromTop (12)); chord.box.setBounds     (b.reduced (2, 1));
        inversion.label.setBounds (row.removeFromTop (12)); inversion.box.setBounds (row.reduced (2, 1));
    }
    ident.removeFromTop (6);
    {
        auto row = ident.removeFromTop (38);
        auto l = row.removeFromLeft (row.getWidth() * 2 / 3);
        lfoRate.label.setBounds (l.removeFromTop (12)); lfoRate.box.setBounds (l.reduced (2, 1));
        row.removeFromTop (12);
        seventhButton.setBounds (row.reduced (2, 1));
    }

    band.removeFromLeft (16);

    // nine encoders, staggered baselines
    Knob* knobs[] = { &density, &gate, &range, &octave, &velocity, &velRandom, &poly, &overlap, &lfoDepth, &vary };
    auto enc = band.removeFromLeft (10 * 58);
    for (int i = 0; i < 10; ++i)
    {
        auto cell = enc.removeFromLeft (58);
        cell.removeFromTop (i % 2 == 0 ? 0 : 26);
        cell = cell.withHeight (108);
        knobs[i]->label.setBounds (cell.removeFromTop (12));
        knobs[i]->slider.setBounds (cell.reduced (1));
    }

    band.removeFromLeft (18);

    // relationship
    auto rel = band.removeFromLeft (200);
    {
        auto row = rel.removeFromTop (38);
        const int half = row.getWidth() / 2;
        auto l = row.removeFromLeft (half);
        source.label.setBounds (l.removeFromTop (12)); source.box.setBounds (l.reduced (3, 1));
        mode.label.setBounds (row.removeFromTop (12)); mode.box.setBounds (row.reduced (3, 1));
    }
    rel.removeFromTop (4);
    {
        auto row = rel.removeFromTop (100);
        const int half = row.getWidth() / 2;
        auto l = row.removeFromLeft (half);
        intensity.label.setBounds (l.removeFromTop (12)); intensity.slider.setBounds (l.reduced (4));
        offset.label.setBounds (row.removeFromTop (12)); offset.slider.setBounds (row.reduced (4));
    }

    band.removeFromLeft (8);
    motivus.setBounds (band.withHeight (150));
}

// ---------------------------------------------------------------------------
juce::AudioProcessorEditor* EphemerisProcessor::createEditor()
{
    return new EphemerisEditor (*this);
}
