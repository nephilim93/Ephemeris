#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "EphemerisLookAndFeel.h"

// ---------------------------------------------------------------------------
// OrbitView — the orrery.
//
//   * An off-centre sun (root/scale).
//   * Four fixed eccentric orbits; each sphere's position along its orbit
//     is its Octave (-2..+2). Drag a sphere to change register.
//   * Sphere radius = density; LED ring = density value; ring flashes on
//     every note (telemetry from the processor).
//   * Constellation lines = relationships (solid follow, dashed contrary,
//     dotted shadow), coloured by the listening agent.
//   * Click a sphere to focus it — the editor's band follows.
// ---------------------------------------------------------------------------

class OrbitView : public juce::Component,
                  private juce::Timer
{
public:
    explicit OrbitView (EphemerisProcessor&);
    ~OrbitView() override = default;

    std::function<void (int)> onFocusChanged;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp   (const juce::MouseEvent&) override;

private:
    struct Orbit
    {
        float cx, cy;        // centre offset from the sun (in design units)
        float rx, ry;        // radii
        float tiltDeg;
        float baseU;         // orbit parameter (0..1) at octave 0
        float spanU;         // parameter travel across the full octave range
    };

    static constexpr int   numAgents = EphemerisProcessor::numAgents;
    static constexpr float designW = 1000.0f, designH = 520.0f;
    static const Orbit kOrbits[numAgents];

    juce::Point<float> orbitPoint (int agent, float u) const;
    float  orbitU (int agent) const;                 // from Octave param
    float  nearestU (int agent, juce::Point<float> p) const;
    juce::Point<float> spherePos (int agent) const;
    float  sphereRadius (int agent) const;
    juce::Point<float> sunPos() const;

    float scale() const;                             // design -> pixels
    juce::Point<float> toPx (juce::Point<float> design) const;

    int  hitSphere (juce::Point<float> px) const;
    void timerCallback() override;

    float paramNorm (const juce::String& id) const;  // 0..1
    int   paramInt  (const juce::String& id) const;
    void  setOctave (int agent, int octave);

    EphemerisProcessor& proc;

    std::array<uint32_t, numAgents> lastCount {};
    std::array<float,    numAgents> flash {};        // 0..1, decays
    std::array<float,    numAgents> trailU {};       // recent u for the trail

    int dragging = -1;
};
