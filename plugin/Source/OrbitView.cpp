#include "OrbitView.h"

using namespace ephemeris::ui;

// Design-space geometry from the v2 mockup (sun at 400,300 in a 1000x520 field).
// cx/cy are offsets from the sun.
const OrbitView::Orbit OrbitView::kOrbits[] =
{
    //  cx    cy    rx    ry    tilt  baseU  spanU
    { -10.f,  10.f, 215.f, 160.f,  18.f, 0.28f, 0.16f },   // A — main inner orbit
    {  25.f, -15.f, 150.f, 118.f, -35.f, 0.62f, 0.16f },   // B — tight, tilted
    {  40.f,  30.f, 330.f, 215.f, -12.f, 0.86f, 0.14f },   // C — wide, slow (bass)
    {  10.f,  -8.f, 128.f,  96.f,  40.f, 0.93f, 0.18f },   // D — closest
};

static const char* kPrefix[] = { "A_", "B_", "C_", "D_" };
static const char* kNumerals[] = { "", "i", "v", "ii", "vi", "iii", "vii", "iv" };

OrbitView::OrbitView (EphemerisProcessor& p) : proc (p)
{
    for (int i = 0; i < numAgents; ++i)
    {
        lastCount[(size_t) i] = proc.activityCount (i);
        trailU[(size_t) i]    = orbitU (i);
    }
    startTimerHz (40);
}

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------
float OrbitView::scale() const
{
    return juce::jmin ((float) getWidth() / designW, (float) getHeight() / designH);
}

juce::Point<float> OrbitView::toPx (juce::Point<float> d) const
{
    const float s = scale();
    const float ox = ((float) getWidth()  - designW * s) * 0.5f;
    const float oy = ((float) getHeight() - designH * s) * 0.5f;
    return { ox + d.x * s, oy + d.y * s };
}

juce::Point<float> OrbitView::sunPos() const { return toPx ({ 400.0f, 300.0f }); }

juce::Point<float> OrbitView::orbitPoint (int agent, float u) const
{
    const auto& o = kOrbits[agent];
    const float a = u * juce::MathConstants<float>::twoPi;
    const float t = juce::degreesToRadians (o.tiltDeg);
    const float x = o.rx * std::cos (a), y = o.ry * std::sin (a);
    const juce::Point<float> d (400.0f + o.cx + x * std::cos (t) - y * std::sin (t),
                                300.0f + o.cy + x * std::sin (t) + y * std::cos (t));
    return toPx (d);
}

float OrbitView::orbitU (int agent) const
{
    const auto& o = kOrbits[agent];
    const int oct = paramInt (juce::String (kPrefix[agent]) + "octave");    // -2..2
    return o.baseU + (float) oct / 2.0f * (o.spanU * 0.5f);
}

float OrbitView::nearestU (int agent, juce::Point<float> p) const
{
    // Sample the reachable segment and pick the closest point.
    const auto& o = kOrbits[agent];
    float bestU = o.baseU, bestD = 1e9f;
    for (int i = 0; i <= 40; ++i)
    {
        const float u = o.baseU - o.spanU * 0.5f + o.spanU * (float) i / 40.0f;
        const float d = orbitPoint (agent, u).getDistanceFrom (p);
        if (d < bestD) { bestD = d; bestU = u; }
    }
    return bestU;
}

juce::Point<float> OrbitView::spherePos (int agent) const
{
    return orbitPoint (agent, orbitU (agent));
}

float OrbitView::sphereRadius (int agent) const
{
    const float dens = paramNorm (juce::String (kPrefix[agent]) + "density");
    return (16.0f + 22.0f * dens) * scale();
}

// ---------------------------------------------------------------------------
// Parameters
// ---------------------------------------------------------------------------
float OrbitView::paramNorm (const juce::String& id) const
{
    if (auto* p = proc.apvts.getParameter (id))
        return p->getValue();
    return 0.0f;
}

int OrbitView::paramInt (const juce::String& id) const
{
    if (auto* v = proc.apvts.getRawParameterValue (id))
        return (int) std::lround (v->load());
    return 0;
}

void OrbitView::setOctave (int agent, int octave)
{
    if (auto* p = proc.apvts.getParameter (juce::String (kPrefix[agent]) + "octave"))
    {
        octave = juce::jlimit (-2, 2, octave);
        const float norm = p->convertTo0to1 ((float) octave);
        p->setValueNotifyingHost (norm);
    }
}

// ---------------------------------------------------------------------------
// Interaction
// ---------------------------------------------------------------------------
int OrbitView::hitSphere (juce::Point<float> px) const
{
    int best = -1; float bestD = 1e9f;
    for (int i = 0; i < numAgents; ++i)
    {
        const float d = spherePos (i).getDistanceFrom (px);
        if (d < sphereRadius (i) + 16.0f * scale() && d < bestD) { bestD = d; best = i; }
    }
    return best;
}

void OrbitView::mouseDown (const juce::MouseEvent& e)
{
    const int hit = hitSphere (e.position);
    if (hit >= 0)
    {
        dragging = hit;
        if (proc.focusedAgent != hit)
        {
            proc.focusedAgent = hit;
            if (onFocusChanged) onFocusChanged (hit);
        }
        if (auto* p = proc.apvts.getParameter (juce::String (kPrefix[hit]) + "octave"))
            p->beginChangeGesture();
        repaint();
    }
}

void OrbitView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    const auto& o = kOrbits[dragging];
    const float u = nearestU (dragging, e.position);
    // u -> octave: inverse of orbitU
    const float rel = (u - o.baseU) / (o.spanU * 0.5f);      // -1..1
    setOctave (dragging, (int) std::lround (rel * 2.0f));
}

void OrbitView::mouseUp (const juce::MouseEvent&)
{
    if (dragging >= 0)
        if (auto* p = proc.apvts.getParameter (juce::String (kPrefix[dragging]) + "octave"))
            p->endChangeGesture();
    dragging = -1;
}

void OrbitView::resized() {}

void OrbitView::timerCallback()
{
    bool dirty = false;
    for (int i = 0; i < numAgents; ++i)
    {
        const uint32_t c = proc.activityCount (i);
        if (c != lastCount[(size_t) i])
        {
            lastCount[(size_t) i] = c;
            flash[(size_t) i] = 1.0f;
            dirty = true;
        }
        else if (flash[(size_t) i] > 0.0f)
        {
            flash[(size_t) i] = juce::jmax (0.0f, flash[(size_t) i] - 0.09f);
            dirty = true;
        }

        // trail eases toward current position
        const float target = orbitU (i);
        const float cur = trailU[(size_t) i];
        if (std::abs (target - cur) > 0.0005f)
        {
            trailU[(size_t) i] = cur + (target - cur) * 0.12f;
            dirty = true;
        }
    }
    if (dirty || dragging >= 0 || paramInt ("loop") > 0) repaint();
}

// ---------------------------------------------------------------------------
// Paint
// ---------------------------------------------------------------------------
void OrbitView::paint (juce::Graphics& g)
{
    const float s = scale();

    // --- Orbits (engraved) + octave ticks + coloured trail ---------------
    for (int i = 0; i < numAgents; ++i)
    {
        juce::Path orbit;
        for (int k = 0; k <= 180; ++k)
        {
            const auto pt = orbitPoint (i, (float) k / 180.0f);
            if (k == 0) orbit.startNewSubPath (pt); else orbit.lineTo (pt);
        }
        orbit.closeSubPath();
        g.setColour (brassEngr);
        g.strokePath (orbit, juce::PathStrokeType (1.1f * s));

        // register ticks across the reachable span (5 octave positions)
        const auto& o = kOrbits[i];
        for (int t = 0; t < 5; ++t)
        {
            const float u  = o.baseU - o.spanU * 0.5f + o.spanU * (float) t / 4.0f;
            const auto p0 = orbitPoint (i, u), p1 = orbitPoint (i, u + 0.003f);
            auto n = (p1 - p0); n = { -n.y, n.x };
            const float len = std::hypot (n.x, n.y); if (len > 0) n /= len;
            g.setColour (brassDark.withAlpha (0.7f));
            g.drawLine ({ p0 - n * 3.5f * s, p0 + n * 3.5f * s }, 1.0f);
        }

        // trail: from eased position to actual
        const float uTrail = trailU[(size_t) i], uNow = orbitU (i);
        juce::Path trail;
        const int steps = 18;
        for (int k = 0; k <= steps; ++k)
        {
            const float u = uTrail + (uNow - uTrail) * (float) k / (float) steps
                          - 0.05f * (1.0f - (float) k / (float) steps);
            const auto pt = orbitPoint (i, u);
            if (k == 0) trail.startNewSubPath (pt); else trail.lineTo (pt);
        }
        g.setColour (agentColour[i].withAlpha (0.35f));
        g.strokePath (trail, juce::PathStrokeType (1.6f * s, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // --- Constellation lines ---------------------------------------------
    for (int i = 0; i < numAgents; ++i)
    {
        const juce::String pre = kPrefix[i];
        const int mode = paramInt (pre + "relmode");
        const int src  = paramInt (pre + "relsource");
        const bool enabled = paramNorm (pre + "enabled") >= 0.5f;
        if (mode == 0 || src == i || ! enabled) continue;

        const auto a = spherePos (i), b = spherePos (src);
        const float intensity = paramNorm (pre + "relintensity");
        juce::Line<float> l (a, b);

        g.setColour (agentColour[i].withAlpha (0.25f + 0.6f * intensity));
        const float w = 1.4f * s;
        if (mode == 1)      g.drawLine (l, w);
        else if (mode == 2) { const float d[] = { 7.0f * s, 5.0f * s }; g.drawDashedLine (l, d, 2, w); }
        else                { const float d[] = { 2.0f * s, 6.0f * s }; g.drawDashedLine (l, d, 2, w); }

        // listener marker toward the listening sphere
        const auto m = a + (b - a) * 0.35f;
        g.fillEllipse (m.x - 2.4f * s, m.y - 2.4f * s, 4.8f * s, 4.8f * s);
    }

    // --- Sun ----------------------------------------------------------------
    {
        const auto c = sunPos();
        const float r = 44.0f * s;
        g.setColour (brass.withAlpha (0.07f));
        g.fillEllipse (c.x - r * 1.35f, c.y - r * 1.35f, r * 2.7f, r * 2.7f);
        g.setColour (surface);
        g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
        g.setColour (brass);
        g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 3.0f * s);
        g.setColour (brassEngr);
        g.drawEllipse (c.x - r * 0.82f, c.y - r * 0.82f, r * 1.64f, r * 1.64f, 1.0f);

        // Loop progress: a brass arc sweeping around the sun once per cycle
        if (paramInt ("loop") > 0)
        {
            const float ph = proc.loopPhase();
            juce::Path arc;
            const float ra = r * 1.18f;
            arc.addCentredArc (c.x, c.y, ra, ra, 0.0f, 0.0f,
                               ph * juce::MathConstants<float>::twoPi, true);
            g.setColour (brass.withAlpha (0.75f));
            g.strokePath (arc, juce::PathStrokeType (2.0f * s, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
            g.setColour (brassEngr);
            g.drawEllipse (c.x - ra, c.y - ra, ra * 2, ra * 2, 0.8f);
        }

        const int root = paramInt ("root");
        for (int i = 0; i < 12; ++i)
        {
            const float a = juce::degreesToRadians (90.0f - (float) i * 30.0f);
            const float px = c.x + r * 0.89f * std::cos (a), py = c.y - r * 0.89f * std::sin (a);
            const float dr = (i == root ? 3.2f : 1.6f) * s;
            g.setColour (i == root ? brass : brassDark);
            g.fillEllipse (px - dr, py - dr, dr * 2, dr * 2);
        }

        static const char* names[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
        static const char* scales[] = { "major","minor","dorian","mixolydian","pent major","pent minor","whole tone" };
        g.setColour (ink);
        g.setFont (engraved (26.0f * s));
        g.drawText (names[juce::jlimit (0, 11, root)],
                    juce::Rectangle<float> (c.x - r, c.y - r * 0.62f, r * 2, r * 0.9f),
                    juce::Justification::centred);
        g.setColour (brass);
        g.setFont (engraved (10.0f * s).withExtraKerningFactor (0.25f));
        g.drawText (scales[juce::jlimit (0, 6, paramInt ("scale"))],
                    juce::Rectangle<float> (c.x - r, c.y + r * 0.12f, r * 2, r * 0.45f),
                    juce::Justification::centred);
    }

    // --- Spheres -------------------------------------------------------------
    for (int i = 0; i < numAgents; ++i)
    {
        const juce::String pre = kPrefix[i];
        const auto  p       = spherePos (i);
        const float rad     = sphereRadius (i);
        const bool  enabled = paramNorm (pre + "enabled") >= 0.5f;
        const float lit     = enabled ? 1.0f : 0.3f;
        const float fl      = flash[(size_t) i];
        const auto  col     = agentColour[i];
        const float dens    = paramNorm (pre + "density");

        if (fl > 0.0f && enabled)
        {
            g.setColour (col.withAlpha (0.28f * fl));
            const float gr = rad + 10.0f * s + 8.0f * s * fl;
            g.fillEllipse (p.x - gr, p.y - gr, gr * 2, gr * 2);
        }

        // bezel
        const float rb = rad + 14.0f * s;
        g.setColour (surface);
        g.fillEllipse (p.x - rb, p.y - rb, rb * 2, rb * 2);
        g.setColour (brass.withAlpha (enabled ? 1.0f : 0.5f));
        g.drawEllipse (p.x - rb, p.y - rb, rb * 2, rb * 2, 2.0f * s);

        // LED ring = density, brighter with flash
        const float rr = rad + 9.0f * s;
        const int leds = 48;
        for (int k = 0; k < leds; ++k)
        {
            const float t = (float) k / (float) (leds - 1);
            const float a = juce::degreesToRadians (225.0f - t * 270.0f);
            const float lx = p.x + rr * std::cos (a), ly = p.y - rr * std::sin (a);
            const float dr = 1.9f * s;
            if (t <= dens)
            {
                g.setColour (col.withAlpha (juce::jlimit (0.2f, 1.0f, (0.35f + 0.65f * lit) * (0.7f + 0.3f * fl))));
                g.fillEllipse (lx - dr, ly - dr, dr * 2, dr * 2);
            }
            else
            {
                g.setColour (brassEngr.withAlpha (0.7f));
                g.fillEllipse (lx - dr * 0.7f, ly - dr * 0.7f, dr * 1.4f, dr * 1.4f);
            }
        }

        // body
        g.setColour (col.withAlpha (0.55f + 0.45f * lit));
        g.fillEllipse (p.x - rad, p.y - rad, rad * 2, rad * 2);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.fillEllipse (p.x - rad * 0.3f - rad * 0.35f, p.y - rad * 0.3f - rad * 0.35f, rad * 0.7f, rad * 0.7f);

        // chord numeral (or nothing when Off)
        const int chordChoice = paramInt (pre + "chord");
        g.setColour (surfaceDeep);
        g.setFont (engraved (rad * 0.9f, true));
        g.drawText (kNumerals[juce::jlimit (0, 7, chordChoice)],
                    juce::Rectangle<float> (p.x - rad, p.y - rad, rad * 2, rad * 2),
                    juce::Justification::centred);

        // name
        g.setColour (col.withAlpha (enabled ? 0.95f : 0.5f));
        g.setFont (engraved (12.0f * s).withExtraKerningFactor (0.35f));
        static const char* nm[] = { "a", "b", "c", "d" };
        g.drawText (nm[i], juce::Rectangle<float> (p.x - 40, p.y - rad - 30.0f * s, 80, 14.0f * s),
                    juce::Justification::centred);

        // focus ring
        if (proc.focusedAgent == i)
        {
            g.setColour (brass.withAlpha (0.85f));
            const float fr = rb + 7.0f * s;
            juce::Path ring, dashed;
            ring.addEllipse (p.x - fr, p.y - fr, fr * 2, fr * 2);
            const float d[] = { 3.0f * s, 5.0f * s };
            juce::PathStrokeType (1.0f).createDashedStroke (dashed, ring, d, 2);
            g.fillPath (dashed);
        }
    }
}
