#pragma once

#include <array>
#include <cstdint>
#include "ephemeris/Scale.h"

// ---------------------------------------------------------------------------
// EPHEMERIS engine — portable generative core.
// Session 5: pitch selection now goes through Scale (root + type + span)
// instead of a hardcoded note table.
// ---------------------------------------------------------------------------

namespace ephemeris
{

struct MidiEvent
{
    enum class Type : uint8_t { NoteOn, NoteOff };
    Type    type;
    uint8_t note;
    uint8_t velocity;
    int     sampleOffset;
};

struct EventList
{
    static constexpr int capacity = 256;
    std::array<MidiEvent, capacity> events;
    int count = 0;

    void add (MidiEvent e) { if (count < capacity) events[(size_t) count++] = e; }
    void clear() { count = 0; }
};

struct BlockContext
{
    bool   playing      = false;
    double bpm          = 120.0;
    double ppqPosition  = 0.0;
    double sampleRate   = 44100.0;
    int    numSamples   = 0;

    double gridPpq      = 0.5;
    float  density      = 0.7f;
    float  gate         = 0.6f;

    // --- Session 5: pitch vocabulary ---
    Scale::Type scaleType = Scale::Type::PentatonicMajor;
    int         rootNote  = 0;      // 0..11 = C..B
    int         degreeSpan = 8;     // random degree drawn from [0, span)
};

class PulseEngine
{
public:
    PulseEngine() = default;

    void reset (uint64_t seed);
    void process (const BlockContext& ctx, EventList& out);

private:
    uint64_t rngState = 0x9E3779B97F4A7C15ull;
    uint32_t nextRandom();
    float    nextFloat01();

    long lastGridIndex       = -1;
    int  currentNote         = -1;
    int  samplesUntilNoteOff = -1;
};

} // namespace ephemeris
