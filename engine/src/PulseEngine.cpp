#include "ephemeris/PulseEngine.h"
#include <cmath>

namespace ephemeris
{

void PulseEngine::reset (uint64_t seed)
{
    rngState = seed != 0 ? seed : 0x9E3779B97F4A7C15ull;
    lastGridIndex       = -1;
    currentNote         = -1;
    samplesUntilNoteOff = -1;
}

uint32_t PulseEngine::nextRandom()
{
    rngState ^= rngState >> 12;
    rngState ^= rngState << 25;
    rngState ^= rngState >> 27;
    return (uint32_t) ((rngState * 0x2545F4914F6CDD1Dull) >> 32);
}

float PulseEngine::nextFloat01()
{
    return (float) (nextRandom() >> 8) / (float) (1u << 24);
}

void PulseEngine::process (const BlockContext& ctx, EventList& out)
{
    out.clear();

    if (! ctx.playing)
    {
        if (currentNote >= 0)
        {
            out.add ({ MidiEvent::Type::NoteOff, (uint8_t) currentNote, 0, 0 });
            currentNote = -1;
            samplesUntilNoteOff = -1;
        }
        lastGridIndex = -1;
        return;
    }

    const double samplesPerQuarter = ctx.sampleRate * 60.0 / ctx.bpm;
    const double ppqPerSample      = 1.0 / samplesPerQuarter;
    const double blockEndPpq       = ctx.ppqPosition + ctx.numSamples * ppqPerSample;

    int gateSamples = (int) (ctx.gridPpq * samplesPerQuarter * ctx.gate);
    if (gateSamples < 1) gateSamples = 1;

    long gridIndex = (long) std::ceil (ctx.ppqPosition / ctx.gridPpq - 1.0e-9);

    for (; (double) gridIndex * ctx.gridPpq < blockEndPpq; ++gridIndex)
    {
        if (gridIndex == lastGridIndex)
            continue;

        lastGridIndex = gridIndex;

        if (nextFloat01() >= ctx.density)
            continue;

        const double eventPpq = (double) gridIndex * ctx.gridPpq;
        int offset = (int) std::lround ((eventPpq - ctx.ppqPosition) * samplesPerQuarter);
        if (offset < 0)                   offset = 0;
        if (offset > ctx.numSamples - 1)  offset = ctx.numSamples - 1;

        // --- Degree: pinned override, else random within span ------------
        int degree;
        if (ctx.pinnedDegree >= 0)
        {
            degree = ctx.pinnedDegree;
        }
        else
        {
            const int span = ctx.degreeSpan > 0 ? ctx.degreeSpan : 1;
            degree = (int) (nextRandom() % (uint32_t) span);
        }

        const int note = Scale::degreeToMidi (ctx.scaleType, ctx.rootNote,
                                              degree, 60);

        // --- Velocity: base +/- random spread -----------------------------
        int vel = ctx.baseVelocity;
        if (ctx.velRandom > 0.0f)
        {
            // symmetric spread: up to +/- (velRandom * 64)
            const float spread = (nextFloat01() * 2.0f - 1.0f)
                               * ctx.velRandom * 64.0f;
            vel += (int) spread;
        }
        if (vel < 1)   vel = 1;
        if (vel > 127) vel = 127;

        if (currentNote >= 0)
            out.add ({ MidiEvent::Type::NoteOff, (uint8_t) currentNote, 0, offset });

        out.add ({ MidiEvent::Type::NoteOn, (uint8_t) note, (uint8_t) vel, offset });
        currentNote         = note;
        samplesUntilNoteOff = gateSamples;
    }

    if (samplesUntilNoteOff >= 0)
    {
        if (samplesUntilNoteOff < ctx.numSamples)
        {
            if (currentNote >= 0)
            {
                out.add ({ MidiEvent::Type::NoteOff, (uint8_t) currentNote, 0,
                           samplesUntilNoteOff });
                currentNote = -1;
            }
            samplesUntilNoteOff = -1;
        }
        else
        {
            samplesUntilNoteOff -= ctx.numSamples;
        }
    }
}

} // namespace ephemeris
