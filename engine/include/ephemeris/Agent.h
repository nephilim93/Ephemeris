#pragma once

#include <array>
#include <cstdint>
#include "ephemeris/Scale.h"

// ---------------------------------------------------------------------------
// EPHEMERIS engine — four agents, routable relationships, polyphony.
//
// Polyphony: each triggered note has a 'polyphony' chance of carrying a
// companion note at a consonant interval (a 3rd or a 5th in scale degrees,
// chosen per event). Agents can therefore speak in dyads — instant
// counterpoint thickening without a second agent.
// ---------------------------------------------------------------------------

namespace ephemeris
{

struct MidiEvent
{
    enum class Type : uint8_t { NoteOn, NoteOff };
    Type    type;
    uint8_t channel;
    uint8_t note;
    uint8_t velocity;
    int     sampleOffset;
};

struct EventList
{
    static constexpr int capacity = 512;
    std::array<MidiEvent, capacity> events;
    int count = 0;

    void add (MidiEvent e) { if (count < capacity) events[(size_t) count++] = e; }
    void clear() { count = 0; }
};

struct Transport
{
    bool   playing     = false;
    double bpm         = 120.0;
    double ppqPosition = 0.0;
    double sampleRate  = 44100.0;
    int    numSamples  = 0;
};

struct GlobalMusic
{
    Scale::Type scaleType    = Scale::Type::PentatonicMajor;
    int         rootNote     = 0;
    int         pinnedDegree = -1;
};

enum class RelMode : uint8_t { Free = 0, Follow, Contrary, Shadow };

struct AgentParams
{
    bool   enabled      = true;
    double gridPpq      = 0.5;
    float  density      = 0.7f;
    float  gate         = 0.6f;
    int    degreeSpan   = 8;
    int    octaveOffset = 0;
    int    baseVelocity = 96;
    float  velRandom    = 0.2f;
    int    channel      = 1;

    float  polyphony    = 0.0f;    // 0..1 chance of a companion note (dyad)

    RelMode relMode      = RelMode::Free;
    float   relIntensity = 0.6f;
    int     relOffset    = 2;
    int     relSource    = 0;
};

class Agent
{
public:
    void reset (uint64_t seed);

    void process (const Transport& t,
                  const GlobalMusic& g,
                  const AgentParams& p,
                  const Agent* source,
                  EventList& out);

    int lastDegree() const { return lastPlayedDegree; }

    int degreeAgo (int stepsAgo) const
    {
        if (stepsAgo < 1)            stepsAgo = 1;
        if (stepsAgo > historySize)  stepsAgo = historySize;
        if (historySize == 0)        return 0;
        int idx = historyWrite - stepsAgo;
        if (idx < 0) idx += historyCapacity;
        return degreeHistory[(size_t) idx];
    }

private:
    static constexpr int historyCapacity = 16;
    static constexpr int maxVoices       = 2;      // main + companion

    uint64_t rngState = 1;
    uint32_t nextRandom();
    float    nextFloat01();

    int  chooseDegree (const GlobalMusic& g, const AgentParams& p,
                       const Agent* source);
    void pushHistory (int degree);
    void releaseActive (EventList& out, uint8_t ch, int sampleOffset);

    long lastGridIndex       = -1;
    int  samplesUntilNoteOff = -1;

    std::array<int, maxVoices> activeNotes { -1, -1 };
    int activeCount = 0;

    int lastPlayedDegree = 0;

    std::array<int, historyCapacity> degreeHistory {};
    int historyWrite = 0;
    int historySize  = 0;
};

class Ensemble
{
public:
    static constexpr int maxAgents = 4;

    void reset (uint64_t seed);

    void process (const Transport& t,
                  const GlobalMusic& g,
                  const AgentParams* params,
                  int numAgents,
                  EventList& out);

    Agent& agent (int i) { return agents[(size_t) i]; }

private:
    std::array<Agent, maxAgents> agents;
};

} // namespace ephemeris
