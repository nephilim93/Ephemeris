#pragma once

#include <array>
#include <cstdint>
#include "ephemeris/Scale.h"

// ---------------------------------------------------------------------------
// EPHEMERIS engine — Agents with Relationships (Session 8).
//
// A Relationship shapes how an agent chooses degrees by listening to a
// source agent:
//   FREE     — independent (dice only)
//   FOLLOW   — gravitate to source's last degree + offset (parallel motion)
//   CONTRARY — mirror the source's degree around this agent's span center
//   SHADOW   — replay the source's degree from |offset| notes ago (canon)
// Intensity = probability per note of obeying vs. rolling free. This is the
// humanity dial: 100% is a counterpoint machine, ~40% is a musician with
// opinions.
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

    // --- Relationship (Session 8) ---
    RelMode relMode      = RelMode::Free;
    float   relIntensity = 0.6f;   // 0..1 probability of obeying
    int     relOffset    = 2;      // Follow: degree offset (-7..7)
                                   // Shadow: delay in notes (|offset|, min 1)
};

class Agent
{
public:
    void reset (uint64_t seed);

    // 'source' — the agent this one listens to (nullptr = nobody).
    void process (const Transport& t,
                  const GlobalMusic& g,
                  const AgentParams& p,
                  const Agent* source,
                  EventList& out);

    int lastDegree() const { return lastPlayedDegree; }

    // Degree played 'stepsAgo' notes ago (1 = most recent). For SHADOW.
    int degreeAgo (int stepsAgo) const
    {
        if (stepsAgo < 1)            stepsAgo = 1;
        if (stepsAgo > historySize)  stepsAgo = historySize;
        int idx = historyWrite - stepsAgo;
        if (idx < 0) idx += historyCapacity;
        return degreeHistory[(size_t) idx];
    }

private:
    static constexpr int historyCapacity = 16;

    uint64_t rngState = 1;
    uint32_t nextRandom();
    float    nextFloat01();

    int chooseDegree (const GlobalMusic& g, const AgentParams& p,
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

    // Agent 0 is the leader (no source); agent i listens to agent 0.
    // (A source-routing matrix arrives with the Conductor.)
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
