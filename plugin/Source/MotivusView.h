#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "EphemerisLookAndFeel.h"

// ---------------------------------------------------------------------------
// MotivusView — eight snapshot stars drawn as a small constellation.
//   click           recall (if stored)
//   alt / cmd click store the current state into that star
//   right click     store / clear menu
// Filled star = stored. Bright star = active. Hardware: press = recall,
// long-press = store.
// ---------------------------------------------------------------------------

class MotivusView : public juce::Component,
                    private juce::Timer
{
public:
    explicit MotivusView (EphemerisProcessor& p) : proc (p) { startTimerHz (8); }

    void paint (juce::Graphics& g) override
    {
        using namespace ephemeris::ui;

        g.setColour (brassDark);
        g.setFont (engraved (12.0f).withExtraKerningFactor (0.35f));
        g.drawText ("motivus", getLocalBounds().removeFromTop (16), juce::Justification::centredRight);

        // links
        g.setColour (brassEngr);
        for (auto& l : kLinks)
            g.drawLine (juce::Line<float> (starPos (l[0]), starPos (l[1])), 0.8f);

        const int active = proc.activeSnapshot();
        for (int i = 0; i < EphemerisProcessor::numSnapshots; ++i)
        {
            const bool stored = proc.hasSnapshot (i);
            const bool isActive = (i == active);
            const bool hover = (i == hovered);

            juce::Path star;
            star.addStar (starPos (i), 5, 3.4f, isActive ? 9.0f : 7.2f);

            if (stored)
            {
                g.setColour (isActive ? brassLight : brass.withAlpha (0.85f));
                g.fillPath (star);
                if (isActive)
                {
                    g.setColour (brassLight.withAlpha (0.18f));
                    const auto c = starPos (i);
                    g.fillEllipse (c.x - 14, c.y - 14, 28, 28);
                }
            }
            else
            {
                g.setColour (hover ? brass : brassDark.withAlpha (0.8f));
                g.strokePath (star, juce::PathStrokeType (1.0f));
            }
        }

        g.setColour (brassDark.withAlpha (0.8f));
        g.setFont (engraved (9.5f).withExtraKerningFactor (0.2f));
        g.drawText (juce::String::fromUTF8 ("click recall  \xc2\xb7  \xe2\x8c\xa5 click store"),
                    getLocalBounds().removeFromBottom (14), juce::Justification::centredRight);
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const int h = hit (e.position);
        if (h != hovered) { hovered = h; repaint(); }
    }

    void mouseExit (const juce::MouseEvent&) override { hovered = -1; repaint(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = hit (e.position);
        if (i < 0) return;

        if (e.mods.isPopupMenu())
        {
            juce::PopupMenu m;
            m.addItem (1, "store here");
            m.addItem (2, "clear", proc.hasSnapshot (i));
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                [this, i] (int r)
                {
                    if (r == 1) proc.storeSnapshot (i);
                    if (r == 2) proc.clearSnapshot (i);
                    repaint();
                });
            return;
        }

        if (e.mods.isAltDown() || e.mods.isCommandDown())
            proc.storeSnapshot (i);
        else if (proc.hasSnapshot (i))
            proc.recallSnapshot (i);

        repaint();
    }

private:
    static constexpr float kStars[8][2] =
    {
        { 0.05f, 0.22f }, { 0.25f, 0.42f }, { 0.48f, 0.30f }, { 0.67f, 0.52f },
        { 0.89f, 0.36f }, { 0.38f, 0.68f }, { 0.70f, 0.78f }, { 0.98f, 0.68f },
    };
    static constexpr int kLinks[8][2] =
        { {0,1},{1,2},{2,3},{3,4},{1,5},{5,6},{6,7},{4,7} };

    juce::Point<float> starPos (int i) const
    {
        auto r = getLocalBounds().toFloat().reduced (10.0f, 18.0f);
        return { r.getX() + kStars[i][0] * r.getWidth(),
                 r.getY() + kStars[i][1] * r.getHeight() };
    }

    int hit (juce::Point<float> p) const
    {
        for (int i = 0; i < 8; ++i)
            if (starPos (i).getDistanceFrom (p) < 11.0f) return i;
        return -1;
    }

    void timerCallback() override { repaint(); }   // state may change via host/preset load

    EphemerisProcessor& proc;
    int hovered = -1;
};
