#pragma once

#include <array>
#include <cstdint>

// ---------------------------------------------------------------------------
// EPHEMERIS engine — portable generative core.
//
// Design rules (these are load-bearing for the hardware future):
//   * Pure C++17. No JUCE, no OS calls, no heap allocation in process().
//   * Host-agnostic: the caller supplies musical time; the engine returns
//     events with sample offsets. It doesn't know what a plugin or a DAW is.
//   * Deterministic: seedable RNG, so a performance can be reproduced.
//
// Today it holds the Session-4 pulse generator. The four agents and the
// Conductor will grow inside this library, never inside the plugin.
// ---------------------------------------------------------------------------

namespace ephemeris
{

struct MidiEvent
{
    enum class Type : uint8_t { NoteOn, NoteOff };
    Type    type;
    uint8_t note;
    uint8_t velocity;
    int     sampleOffset;   // position within the current block
};

// Fixed-capacity event list: no allocation, audio-thread safe.
struct EventList
{
    static constexpr int capacity = 256;
    std::array<MidiEvent, capacity> events;
    int count = 0;

    void add (MidiEvent e) { if (count < capacity) events[(size_t) count++] = e; }
    void clear() { count = 0; }
};

// Parameters for one processing block — plain values, host-agnostic.
struct BlockContext
{
    bool   playing      = false;
    double bpm          = 120.0;
    double ppqPosition  = 0.0;
    double sampleRate   = 44100.0;
    int    numSamples   = 0;

    double gridPpq      = 0.5;    // musical division in quarter notes
    float  density      = 0.7f;   // 0..1 probability per grid step
    float  gate         = 0.6f;   // note length as fraction of division
};

class PulseEngine
{
public:
    PulseEngine() = default;

    void reset (uint64_t seed);

    // Fills 'out' with the events for this block. Allocation-free.
    void process (const BlockContext& ctx, EventList& out);

private:
    // xorshift64* — tiny, fast, deterministic, embedded-friendly.
    uint64_t rngState = 0x9E3779B97F4A7C15ull;
    uint32_t nextRandom();
    float    nextFloat01();

    long lastGridIndex       = -1;
    int  currentNote         = -1;
    int  samplesUntilNoteOff = -1;
};

} // namespace ephemeris
