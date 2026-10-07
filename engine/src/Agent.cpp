#include "ephemeris/Agent.h"
#include <cmath>

namespace ephemeris
{

void Agent::reset (uint64_t seed)
{
    rngState = seed != 0 ? seed : 0x9E3779B97F4A7C15ull;
    lastGridIndex       = -1;
    samplesUntilNoteOff = -1;
    activeNotes         = { -1, -1 };
    activeCount         = 0;
    lastPlayedDegree    = 0;
    historyWrite        = 0;
    historySize         = 0;
    degreeHistory.fill (0);
}

uint32_t Agent::nextRandom()
{
    rngState ^= rngState >> 12;
    rngState ^= rngState << 25;
    rngState ^= rngState >> 27;
    return (uint32_t) ((rngState * 0x2545F4914F6CDD1Dull) >> 32);
}

float Agent::nextFloat01()
{
    return (float) (nextRandom() >> 8) / (float) (1u << 24);
}

void Agent::pushHistory (int degree)
{
    degreeHistory[(size_t) historyWrite] = degree;
    historyWrite = (historyWrite + 1) % historyCapacity;
    if (historySize < historyCapacity) ++historySize;
}

void Agent::releaseActive (EventList& out, uint8_t ch, int sampleOffset)
{
    for (int v = 0; v < maxVoices; ++v)
    {
        if (activeNotes[(size_t) v] >= 0)
        {
            out.add ({ MidiEvent::Type::NoteOff, ch,
                       (uint8_t) activeNotes[(size_t) v], 0, sampleOffset });
            activeNotes[(size_t) v] = -1;
        }
    }
    activeCount = 0;
}

int Agent::chooseDegree (const GlobalMusic& g, const AgentParams& p,
                         const Agent* source)
{
    if (g.pinnedDegree >= 0)
        return g.pinnedDegree;

    const int span = p.degreeSpan > 0 ? p.degreeSpan : 1;
    const int freeRoll = (int) (nextRandom() % (uint32_t) span);

    if (p.relMode == RelMode::Free || source == nullptr)
        return freeRoll;

    if (nextFloat01() >= p.relIntensity)
        return freeRoll;

    int target = freeRoll;

    switch (p.relMode)
    {
        case RelMode::Follow:
            target = source->lastDegree() + p.relOffset;
            break;

        case RelMode::Contrary:
        {
            const int center = span / 2;
            target = 2 * center - source->lastDegree();
            break;
        }

        case RelMode::Shadow:
        {
            int delay = p.relOffset >= 0 ? p.relOffset : -p.relOffset;
            if (delay < 1) delay = 1;
            target = source->degreeAgo (delay);
            break;
        }

        default:
            break;
    }

    const int lo = 0;
    const int hi = span + 6;
    if (target < lo) target = lo;
    if (target > hi) target = hi;
    return target;
}

void Agent::process (const Transport& t,
                     const GlobalMusic& g,
                     const AgentParams& p,
                     const Agent* source,
                     EventList& out)
{
    const uint8_t ch = (uint8_t) (p.channel < 1 ? 1 : (p.channel > 16 ? 16 : p.channel));

    if (! t.playing || ! p.enabled)
    {
        releaseActive (out, ch, 0);
        samplesUntilNoteOff = -1;
        lastGridIndex = -1;
        return;
    }

    const double samplesPerQuarter = t.sampleRate * 60.0 / t.bpm;
    const double ppqPerSample      = 1.0 / samplesPerQuarter;
    const double blockEndPpq       = t.ppqPosition + t.numSamples * ppqPerSample;

    int gateSamples = (int) (p.gridPpq * samplesPerQuarter * p.gate);
    if (gateSamples < 1) gateSamples = 1;

    long gridIndex = (long) std::ceil (t.ppqPosition / p.gridPpq - 1.0e-9);

    for (; (double) gridIndex * p.gridPpq < blockEndPpq; ++gridIndex)
    {
        if (gridIndex == lastGridIndex)
            continue;

        lastGridIndex = gridIndex;

        if (nextFloat01() >= p.density)
            continue;

        const double eventPpq = (double) gridIndex * p.gridPpq;
        int offset = (int) std::lround ((eventPpq - t.ppqPosition) * samplesPerQuarter);
        if (offset < 0)                 offset = 0;
        if (offset > t.numSamples - 1)  offset = t.numSamples - 1;

        const int degree = chooseDegree (g, p, source);

        const int baseMidi = 60 + p.octaveOffset * 12;
        const int note = Scale::degreeToMidi (g.scaleType, g.rootNote,
                                              degree, baseMidi);

        int vel = p.baseVelocity;
        if (p.velRandom > 0.0f)
        {
            const float spread = (nextFloat01() * 2.0f - 1.0f) * p.velRandom * 64.0f;
            vel += (int) spread;
        }
        if (vel < 1)   vel = 1;
        if (vel > 127) vel = 127;

        releaseActive (out, ch, offset);

        out.add ({ MidiEvent::Type::NoteOn, ch, (uint8_t) note, (uint8_t) vel, offset });
        activeNotes[0] = note;
        activeCount    = 1;

        // --- Polyphony: companion note at a consonant interval ----------
        if (p.polyphony > 0.0f && nextFloat01() < p.polyphony)
        {
            // A 3rd or a 5th above, in scale degrees (2 or 4).
            const int intervalDeg  = (nextRandom() & 1u) ? 2 : 4;
            const int companion    = Scale::degreeToMidi (g.scaleType, g.rootNote,
                                                          degree + intervalDeg,
                                                          baseMidi);
            if (companion != note)
            {
                // Companion slightly softer — reads as harmony, not unison blast.
                int cvel = vel - 12;
                if (cvel < 1) cvel = 1;

                out.add ({ MidiEvent::Type::NoteOn, ch, (uint8_t) companion,
                           (uint8_t) cvel, offset });
                activeNotes[1] = companion;
                activeCount    = 2;
            }
        }

        samplesUntilNoteOff = gateSamples;
        lastPlayedDegree    = degree;
        pushHistory (degree);
    }

    if (samplesUntilNoteOff >= 0)
    {
        if (samplesUntilNoteOff < t.numSamples)
        {
            releaseActive (out, ch, samplesUntilNoteOff);
            samplesUntilNoteOff = -1;
        }
        else
        {
            samplesUntilNoteOff -= t.numSamples;
        }
    }
}

// ---------------------------------------------------------------------------

void Ensemble::reset (uint64_t seed)
{
    for (int i = 0; i < maxAgents; ++i)
        agents[(size_t) i].reset (seed * 0x9E3779B97F4A7C15ull + (uint64_t) (i + 1));
}

void Ensemble::process (const Transport& t,
                        const GlobalMusic& g,
                        const AgentParams* params,
                        int numAgents,
                        EventList& out)
{
    out.clear();

    if (numAgents > maxAgents) numAgents = maxAgents;

    for (int i = 0; i < numAgents; ++i)
    {
        const AgentParams& p = params[i];

        const Agent* source = nullptr;
        if (p.relSource >= 0 && p.relSource < numAgents && p.relSource != i)
            source = &agents[(size_t) p.relSource];

        agents[(size_t) i].process (t, g, p, source, out);
    }
}

} // namespace ephemeris
