#include "ephemeris/Agent.h"
#include <cmath>

namespace ephemeris
{

void Agent::reset (uint64_t seed)
{
    rngState  = seed != 0 ? seed : 0x9E3779B97F4A7C15ull;
    varyState = rngState ^ 0xD1B54A32D192ED03ull;
    lastGridIndex    = -1;
    lastPlayedDegree = 0;
    historyWrite     = 0;
    historySize      = 0;
    degreeHistory.fill (0);
    notesFired = 0;
    for (auto& v : voices) v = {};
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

uint32_t Agent::nextVary()
{
    varyState ^= varyState >> 12;
    varyState ^= varyState << 25;
    varyState ^= varyState >> 27;
    return (uint32_t) ((varyState * 0x2545F4914F6CDD1Dull) >> 32);
}

Agent::Memory Agent::saveMemory() const
{
    Memory m;
    m.rngState         = rngState;
    m.degreeHistory    = degreeHistory;
    m.historyWrite     = historyWrite;
    m.historySize      = historySize;
    m.lastPlayedDegree = lastPlayedDegree;
    return m;
}

void Agent::restoreMemory (const Memory& m)
{
    rngState         = m.rngState;
    degreeHistory    = m.degreeHistory;
    historyWrite     = m.historyWrite;
    historySize      = m.historySize;
    lastPlayedDegree = m.lastPlayedDegree;
}

void Agent::pushHistory (int degree)
{
    degreeHistory[(size_t) historyWrite] = degree;
    historyWrite = (historyWrite + 1) % historyCapacity;
    if (historySize < historyCapacity) ++historySize;
}

// ---------------------------------------------------------------------------
// Voice pool
// ---------------------------------------------------------------------------

void Agent::releaseAll (EventList& out, uint8_t ch, int offset)
{
    for (auto& v : voices)
        if (v.note >= 0)
        {
            out.add ({ MidiEvent::Type::NoteOff, ch, (uint8_t) v.note, 0, offset });
            v.note = -1;
        }
}

void Agent::startVoice (EventList& out, uint8_t ch, int note, int vel,
                        int offset, int offAt)
{
    // Same pitch already sounding: release it first, or its later note-off
    // would silence the new note too.
    for (auto& v : voices)
        if (v.note == note)
        {
            out.add ({ MidiEvent::Type::NoteOff, ch, (uint8_t) v.note, 0, offset });
            v.note = -1;
        }

    // Find a free slot; if none, steal the one releasing soonest.
    Voice* slot = nullptr;
    for (auto& v : voices)
        if (v.note < 0) { slot = &v; break; }

    if (slot == nullptr)
    {
        slot = &voices[0];
        for (auto& v : voices)
            if (v.offAt < slot->offAt) slot = &v;
        out.add ({ MidiEvent::Type::NoteOff, ch, (uint8_t) slot->note, 0, offset });
    }

    out.add ({ MidiEvent::Type::NoteOn, ch, (uint8_t) note, (uint8_t) vel, offset });
    slot->note  = note;
    slot->offAt = offAt;
}

void Agent::flushDue (EventList& out, uint8_t ch, int numSamples)
{
    for (auto& v : voices)
    {
        if (v.note < 0) continue;

        if (v.offAt < numSamples)
        {
            const int at = v.offAt < 0 ? 0 : v.offAt;
            out.add ({ MidiEvent::Type::NoteOff, ch, (uint8_t) v.note, 0, at });
            v.note = -1;
        }
        else
        {
            v.offAt -= numSamples;
        }
    }
}

// ---------------------------------------------------------------------------
// Chords
// ---------------------------------------------------------------------------

ChordTones Agent::buildChord (const GlobalMusic& g, const AgentParams& p)
{
    ChordTones c;
    c.scaleSize = (int) Scale::get (g.scaleType).size;

    const int d = p.chordDegree < 0 ? 0 : p.chordDegree % c.scaleSize;

    c.count = p.seventh ? 4 : 3;
    for (int i = 0; i < c.count; ++i)
        c.tones[(size_t) i] = d + 2 * i;

    int inv = p.inversion;
    if (inv < 0) inv = 0;
    if (inv > c.count - 1) inv = c.count - 1;

    for (int k = 0; k < inv; ++k)
    {
        const int lifted = c.tones[0] + c.scaleSize;
        for (int i = 0; i < c.count - 1; ++i)
            c.tones[(size_t) i] = c.tones[(size_t) i + 1];
        c.tones[(size_t) c.count - 1] = lifted;
    }

    while (c.tones[0] >= c.scaleSize)
        for (int i = 0; i < c.count; ++i)
            c.tones[(size_t) i] -= c.scaleSize;

    return c;
}

int Agent::snapToChord (int degree, const ChordTones& chord)
{
    int best = degree, bestDist = 1 << 20;
    const int size = chord.scaleSize;
    const int octaveOf = degree >= 0 ? degree / size : (degree - size + 1) / size;

    for (int oct = octaveOf - 1; oct <= octaveOf + 1; ++oct)
        for (int i = 0; i < chord.count; ++i)
        {
            const int cand = chord.tones[(size_t) i] + oct * size;
            int dist = cand - degree;
            if (dist < 0) dist = -dist;
            if (dist < bestDist || (dist == bestDist && cand > best))
            {
                bestDist = dist;
                best = cand;
            }
        }
    return best;
}

int Agent::companionDegree (int degree, const ChordTones* chord)
{
    if (chord == nullptr)
        return degree + ((nextRandom() & 1u) ? 2 : 4);

    const int size = chord->scaleSize;
    int best = degree + size;
    for (int oct = 0; oct <= 1; ++oct)
        for (int i = 0; i < chord->count; ++i)
        {
            const int cand = chord->tones[(size_t) i]
                           + ((degree / size) + oct) * size;
            if (cand > degree && cand < best)
                best = cand;
        }
    return best;
}

int Agent::chooseDegree (const GlobalMusic& g, const AgentParams& p,
                         const Agent* source, const ChordTones* chord)
{
    if (g.pinnedDegree >= 0)
        return chord ? snapToChord (g.pinnedDegree, *chord) : g.pinnedDegree;

    const int span = p.degreeSpan > 0 ? p.degreeSpan : 1;

    int freeRoll;
    if (chord)
    {
        int slots = (span * chord->count) / chord->scaleSize;
        if (slots < chord->count) slots = chord->count;
        const int i = (int) (nextRandom() % (uint32_t) slots);
        freeRoll = chord->tones[(size_t) (i % chord->count)]
                 + (i / chord->count) * chord->scaleSize;
    }
    else
    {
        freeRoll = (int) (nextRandom() % (uint32_t) span);
    }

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

    return chord ? snapToChord (target, *chord) : target;
}

// ---------------------------------------------------------------------------
// Process
// ---------------------------------------------------------------------------

void Agent::process (const Transport& t,
                     const GlobalMusic& g,
                     const AgentParams& p,
                     const Agent* source,
                     EventList& out)
{
    const uint8_t ch = (uint8_t) (p.channel < 1 ? 1 : (p.channel > 16 ? 16 : p.channel));

    if (! t.playing || ! p.enabled)
    {
        releaseAll (out, ch, 0);
        lastGridIndex = -1;
        return;
    }

    ChordTones chordStorage;
    const ChordTones* chord = nullptr;
    if (p.chordDegree >= 0)
    {
        chordStorage = buildChord (g, p);
        chord = &chordStorage;
    }

    const double samplesPerQuarter = t.sampleRate * 60.0 / t.bpm;
    const double ppqPerSample      = 1.0 / samplesPerQuarter;
    const double blockEndPpq       = t.ppqPosition + t.numSamples * ppqPerSample;
    const double stepSamples       = p.gridPpq * samplesPerQuarter;

    int gateSamples = (int) (stepSamples * p.gate);
    if (gateSamples < 1) gateSamples = 1;

    const int overlapSamples = (int) (stepSamples * p.overlap);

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

        int degree = chooseDegree (g, p, source, chord);

        // Vary: break the remembered phrase for this one note, using the
        // un-rewound stream so the main sequence stays intact.
        if (p.vary > 0.0f && (float) (nextVary() >> 8) / (float) (1u << 24) < p.vary)
        {
            const int span = p.degreeSpan > 0 ? p.degreeSpan : 1;
            int fresh = (int) (nextVary() % (uint32_t) span);
            degree = chord ? snapToChord (fresh, *chord) : fresh;
        }

        const int baseMidi = 60 + p.octaveOffset * 12;
        const int note = Scale::degreeToMidi (g.scaleType, g.rootNote,
                                              degree, baseMidi);

        // --- Velocity: base + LFO + random --------------------------------
        float velF = (float) p.baseVelocity;

        if (p.lfoDepth > 0.0f && p.lfoPeriodPpq > 0.0)
        {
            const double phase = (eventPpq / p.lfoPeriodPpq) * 6.283185307179586;
            velF += (float) std::sin (phase) * p.lfoDepth * 64.0f;
        }

        if (p.velRandom > 0.0f)
            velF += (nextFloat01() * 2.0f - 1.0f) * p.velRandom * 64.0f;

        int vel = (int) velF;
        if (vel < 1)   vel = 1;
        if (vel > 127) vel = 127;

        // --- Note length = gate + overlap (overlap rings into the next step)
        const int holdSamples = gateSamples + overlapSamples;

        startVoice (out, ch, note, vel, offset, offset + holdSamples);
        ++notesFired;

        if (p.polyphony > 0.0f && nextFloat01() < p.polyphony)
        {
            const int compDeg   = companionDegree (degree, chord);
            const int companion = Scale::degreeToMidi (g.scaleType, g.rootNote,
                                                       compDeg, baseMidi);
            if (companion != note)
            {
                int cvel = vel - 12;
                if (cvel < 1) cvel = 1;
                startVoice (out, ch, companion, cvel, offset, offset + holdSamples);
            }
        }

        lastPlayedDegree = degree;
        pushHistory (degree);
    }

    flushDue (out, ch, t.numSamples);
}

// ---------------------------------------------------------------------------

void Ensemble::reset (uint64_t seed)
{
    for (int i = 0; i < maxAgents; ++i)
        agents[(size_t) i].reset (seed * 0x9E3779B97F4A7C15ull + (uint64_t) (i + 1));
}

void Ensemble::processSpan (const Transport& t, const GlobalMusic& g,
                            const AgentParams* params, int numAgents,
                            EventList& out, int sampleShift)
{
    scratch.clear();
    for (int i = 0; i < numAgents; ++i)
    {
        const AgentParams& p = params[i];
        const Agent* source = nullptr;
        if (p.relSource >= 0 && p.relSource < numAgents && p.relSource != i)
            source = &agents[(size_t) p.relSource];
        agents[(size_t) i].process (t, g, p, source, scratch);
    }
    for (int k = 0; k < scratch.count; ++k)
    {
        MidiEvent e = scratch.events[(size_t) k];
        e.sampleOffset += sampleShift;
        out.add (e);
    }
}

void Ensemble::process (const Transport& t,
                        const GlobalMusic& g,
                        const AgentParams* params,
                        int numAgents,
                        EventList& out)
{
    out.clear();
    if (numAgents > maxAgents) numAgents = maxAgents;

    // ---- Loop off (or transport stopped): forget the phrase --------------
    if (g.loopBars <= 0 || ! t.playing)
    {
        hasMemory  = false;
        memoryBars = 0;
        cycleIndex = -1;
        phase      = 0.0f;
        processSpan (t, g, params, numAgents, out, 0);
        return;
    }

    if (memoryBars != g.loopBars)   // length changed: start a new phrase
    {
        hasMemory  = false;
        memoryBars = g.loopBars;
        cycleIndex = -1;
    }

    const double loopPpq          = 4.0 * (double) g.loopBars;
    const double samplesPerQuarter = t.sampleRate * 60.0 / t.bpm;
    const double blockEndPpq      = t.ppqPosition + t.numSamples / samplesPerQuarter;

    const long cycleAtStart = (long) std::floor (t.ppqPosition / loopPpq + 1.0e-9);
    const long cycleAtEnd   = (long) std::floor ((blockEndPpq - 1.0e-9) / loopPpq);

    // Entering a cycle (first block ever, or after a jump): save or restore.
    auto enterCycle = [&] (long cycle)
    {
        if (cycle == cycleIndex) return;
        cycleIndex = cycle;
        if (hasMemory)
        {
            for (int i = 0; i < numAgents; ++i)
                agents[(size_t) i].restoreMemory (memories[(size_t) i]);
        }
        else
        {
            for (int i = 0; i < numAgents; ++i)
                memories[(size_t) i] = agents[(size_t) i].saveMemory();
            hasMemory = true;
        }
    };

    enterCycle (cycleAtStart);

    if (cycleAtEnd == cycleAtStart)
    {
        processSpan (t, g, params, numAgents, out, 0);
    }
    else
    {
        // Boundary inside this block: split so the rewind lands exactly on it.
        const double boundaryPpq = (double) cycleAtEnd * loopPpq;
        int split = (int) std::lround ((boundaryPpq - t.ppqPosition) * samplesPerQuarter);
        if (split < 0) split = 0;
        if (split > t.numSamples) split = t.numSamples;

        Transport a = t; a.numSamples = split;
        if (split > 0) processSpan (a, g, params, numAgents, out, 0);

        enterCycle (cycleAtEnd);

        Transport b = t;
        b.numSamples  = t.numSamples - split;
        b.ppqPosition = boundaryPpq;
        if (b.numSamples > 0) processSpan (b, g, params, numAgents, out, split);
    }

    const double inCycle = blockEndPpq - (double) cycleIndex * loopPpq;
    phase = (float) (inCycle / loopPpq);
    if (phase < 0.0f) phase = 0.0f;
    if (phase > 1.0f) phase = 1.0f;
}

} // namespace ephemeris
