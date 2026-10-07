#pragma once

#include <array>
#include <cstdint>
#include "ephemeris/Scale.h"

// ---------------------------------------------------------------------------
// EPHEMERIS engine — Agent.
//
// An Agent is one musical voice with its own personality (params), its own
// state, and its own deterministic RNG. The ensemble shares a Transport
// (time) and GlobalMusic (harmony); everything else is per-agent.
//
// Session 7: agents are independent. Relationships (FOLLOW, ANSWER, SHADOW,
// CONTRARY, YIELD, PROVOKE) arrive next — they will read other agents'
// recent output, which is why each Agent records what it just played.
// ---------------------------------------------------------------------------

namespace ephemeris
{

struct MidiEvent
{
    enum class Type : uint8_t { NoteOn, NoteOff };
    Type    type;
    uint8_t channel;    // 1..16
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

// Shared musical time, from the host (or, someday, the hardware clock).
struct Transport
{
    bool   playing     = false;
    double bpm         = 120.0;
    double ppqPosition = 0.0;
    double sampleRate  = 44100.0;
    int    numSamples  = 0;
};

// Shared harmony — the Conductor's future domain.
struct GlobalMusic
{
    Scale::Type scaleType    = Scale::Type::PentatonicMajor;
    int         rootNote     = 0;    // 0..11
    int         pinnedDegree = -1;   // debug: >=0 pins ALL agents to a degree
};

// One agent's personality. Plain values — the plugin (or hardware panel)
// fills this from its controls every block.
struct AgentParams
{
    bool   enabled      = true;
    double gridPpq      = 0.5;
    float  density      = 0.7f;
    float  gate         = 0.6f;
    int    degreeSpan   = 8;
    int    octaveOffset = 0;      // -2..+2, in octaves relative to base C4
    int    baseVelocity = 96;
    float  velRandom    = 0.2f;
    int    channel      = 1;      // MIDI channel 1..16
};

class Agent
{
public:
    void reset (uint64_t seed);

    void process (const Transport& t,
                  const GlobalMusic& g,
                  const AgentParams& p,
                  EventList& out);

    // What this agent last played — the raw material of relationships.
    int lastDegree() const { return lastPlayedDegree; }

private:
    uint64_t rngState = 1;
    uint32_t nextRandom();
    float    nextFloat01();

    long lastGridIndex       = -1;
    int  currentNote         = -1;
    int  samplesUntilNoteOff = -1;
    int  lastPlayedDegree    = 0;
};

// The ensemble: fixed-capacity agent pool. Four is the destination;
// how many are active is the caller's choice per block.
class Ensemble
{
public:
    static constexpr int maxAgents = 4;

    void reset (uint64_t seed);

    void process (const Transport& t,
                  const GlobalMusic& g,
                  const AgentParams* params,   // array of numAgents
                  int numAgents,
                  EventList& out);

    Agent& agent (int i) { return agents[(size_t) i]; }

private:
    std::array<Agent, maxAgents> agents;
};

} // namespace ephemeris
