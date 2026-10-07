#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include "ephemeris/Scale.h"

// ---------------------------------------------------------------------------
// EPHEMERIS engine — agents with chord identity, overlap, and velocity LFO.
//
// Overlap: each note holds past its gate by 'overlap' x one grid step, so
// consecutive notes pile up. Gate 100% + overlap 100% = two steps of ring.
// Drones and moving textures live here.
//
// Velocity LFO: tempo-synced sine on velocity, phase derived from ppq so it
// is deterministic and loop-safe. Depth 0 = off.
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
    int         pinnedDegree = -1;   // engine-level debug hook; no longer in UI

    // Loop: 0 = off, else length in bars (4/4). At each loop boundary every
    // agent's dice are rewound to the loop start, so the phrase repeats.
    int         loopBars     = 0;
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
    float  polyphony    = 0.0f;

    float  overlap      = 0.0f;    // 0..1 : previous notes hold this fraction of a step

    float  vary         = 0.0f;    // 0..1 : per-note chance to break the loop with a fresh roll

    float  lfoDepth     = 0.0f;    // 0..1 : velocity swing (+/- depth * 64)
    double lfoPeriodPpq = 4.0;     // LFO period in quarter notes (4 = one 4/4 bar)

    int    chordDegree  = -1;
    int    inversion    = 0;
    bool   seventh      = false;

    RelMode relMode      = RelMode::Free;
    float   relIntensity = 0.6f;
    int     relOffset    = 2;
    int     relSource    = 0;
};

struct ChordTones
{
    std::array<int, 4> tones {};
    int count = 0;
    int scaleSize = 7;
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

    // Telemetry for UIs / LEDs: increments on every note-on. Plain counter;
    // the host adapter publishes it atomically.
    uint32_t noteCount() const { return notesFired; }

    int degreeAgo (int stepsAgo) const
    {
        if (stepsAgo < 1)            stepsAgo = 1;
        if (stepsAgo > historySize)  stepsAgo = historySize;
        if (historySize == 0)        return 0;
        int idx = historyWrite - stepsAgo;
        if (idx < 0) idx += historyCapacity;
        return degreeHistory[(size_t) idx];
    }

    static ChordTones buildChord (const GlobalMusic& g, const AgentParams& p);

    // Loop memory: the dice and the melodic memory, nothing about timing.
    struct Memory
    {
        uint64_t rngState = 0;
        std::array<int, 16> degreeHistory {};
        int historyWrite = 0, historySize = 0, lastPlayedDegree = 0;
    };
    Memory saveMemory() const;
    void   restoreMemory (const Memory&);

private:
    static constexpr int historyCapacity = 16;
    static constexpr int maxVoices       = 8;

    // A sounding note and when (in samples from the current block start)
    // it should release. offAt may exceed the block; it is decremented by
    // numSamples each block.
    struct Voice
    {
        int note  = -1;
        int offAt = 0;
    };

    uint64_t rngState = 1;
    uint32_t nextRandom();
    float    nextFloat01();

    // Second stream for 'vary': never rewound, so surprises stay surprises
    // and the main stream keeps its exact sequence.
    uint64_t varyState = 0xD1B54A32D192ED03ull;
    uint32_t nextVary();

    int  chooseDegree (const GlobalMusic& g, const AgentParams& p,
                       const Agent* source, const ChordTones* chord);
    int  companionDegree (int degree, const ChordTones* chord);
    void pushHistory (int degree);

    void startVoice   (EventList& out, uint8_t ch, int note, int vel,
                       int offset, int offAt);
    void releaseAll   (EventList& out, uint8_t ch, int offset);
    void flushDue     (EventList& out, uint8_t ch, int numSamples);

    static int snapToChord (int degree, const ChordTones& chord);

    long lastGridIndex = -1;

    std::array<Voice, maxVoices> voices {};

    int lastPlayedDegree = 0;
    uint32_t notesFired  = 0;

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

    // 0..1 progress through the current loop cycle (0 when loop is off).
    float loopPhase() const { return phase; }

private:
    void processSpan (const Transport& t, const GlobalMusic& g,
                      const AgentParams* params, int numAgents,
                      EventList& out, int sampleShift);

    std::array<Agent, maxAgents> agents;

    std::array<Agent::Memory, maxAgents> memories {};
    bool  hasMemory   = false;
    int   memoryBars  = 0;        // loop length the memory was taken for
    long  cycleIndex  = -1;       // which loop cycle we are in
    float phase       = 0.0f;
    EventList scratch;
};

} // namespace ephemeris
