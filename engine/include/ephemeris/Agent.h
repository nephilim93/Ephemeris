#pragma once

#include <array>
#include <cstdint>
#include "ephemeris/Scale.h"

// ---------------------------------------------------------------------------
// EPHEMERIS engine — Session 9: four agents, routable relationships.
//
// Every agent now carries its own Relationship (mode/intensity/offset) AND
// a source selection: which agent it listens to. Topologies emerge from
// routing: chains (A>B>C>D), hubs (all follow A), or conversing pairs.
//
// Processing order note: agents run in index order each block. If agent i
// listens to a source with index > i, it hears that source's *previous
// block* state — a one-block delay, musically negligible and deliberately
// tolerated to keep processing single-pass and allocation-free.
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

    // Relationship — now per-agent with routable source.
    RelMode relMode      = RelMode::Free;
    float   relIntensity = 0.6f;
    int     relOffset    = 2;      // Follow: degree offset. Shadow: delay (|v|, min 1)
    int     relSource    = 0;      // index of the agent listened to (0..3).
                                   // Listening to yourself = Free.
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

    uint64_t rngState = 1;
    uint32_t nextRandom();
    float    nextFloat01();

    int  chooseDegree (const GlobalMusic& g, const AgentParams& p,
                       const Agent* source);
    void pushHistory (int degree);

    long lastGridIndex       = -1;
    int  currentNote         = -1;
    int  samplesUntilNoteOff = -1;
    int  lastPlayedDegree    = 0;

    std::array<int, historyCapacity> degreeHistory {};
    int historyWrite = 0;
    int historySize  = 0;
};

class Ensemble
{
public:
    static constexpr int maxAgents = 4;

    void reset (uint64_t seed);

    // Source routing comes from each agent's params.relSource.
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
