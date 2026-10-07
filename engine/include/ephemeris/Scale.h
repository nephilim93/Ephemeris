#pragma once

#include <cstddef>
#include <cstdint>

// ---------------------------------------------------------------------------
// EPHEMERIS engine — Scale: musical pitch vocabulary.
//
// A Scale maps abstract "degrees" to MIDI notes given a root. Agents think
// in degrees (degree 0, degree 3, "a third above you"); the Scale decides
// what those mean in pitch. This indirection is what will later let the
// Conductor change harmony globally while every agent's logic stays intact.
//
// Header-only, constexpr tables, zero allocation. Embedded-ready.
// ---------------------------------------------------------------------------

namespace ephemeris
{

class Scale
{
public:
    enum class Type : uint8_t
    {
        Major = 0,
        NaturalMinor,
        Dorian,
        Mixolydian,
        PentatonicMajor,
        PentatonicMinor,
        WholeTone,
        Count
    };

    static constexpr int numTypes = (int) Type::Count;

    // Interval tables: semitones from root, one octave.
    // Class-scope so they are valid in a constexpr function on every C++17
    // compiler (GCC for embedded targets rejects static locals there).
    static constexpr uint8_t kMajor[]   = { 0, 2, 4, 5, 7, 9, 11 };
    static constexpr uint8_t kMinor[]   = { 0, 2, 3, 5, 7, 8, 10 };
    static constexpr uint8_t kDorian[]  = { 0, 2, 3, 5, 7, 9, 10 };
    static constexpr uint8_t kMixo[]    = { 0, 2, 4, 5, 7, 9, 10 };
    static constexpr uint8_t kPentMaj[] = { 0, 2, 4, 7, 9 };
    static constexpr uint8_t kPentMin[] = { 0, 3, 5, 7, 10 };
    static constexpr uint8_t kWhole[]   = { 0, 2, 4, 6, 8, 10 };

    struct Def { const uint8_t* steps; uint8_t size; };

    static constexpr Def get (Type t)
    {
        switch (t)
        {
            case Type::Major:           return { kMajor,   7 };
            case Type::NaturalMinor:    return { kMinor,   7 };
            case Type::Dorian:          return { kDorian,  7 };
            case Type::Mixolydian:      return { kMixo,    7 };
            case Type::PentatonicMajor: return { kPentMaj, 5 };
            case Type::PentatonicMinor: return { kPentMin, 5 };
            case Type::WholeTone:       return { kWhole,   6 };
            default:                    return { kMajor,   7 };
        }
    }

    // Degree -> MIDI note. Degrees beyond the scale size wrap into higher
    // octaves (degree 7 of a 7-note scale = root, one octave up).
    // root: 0..11 (C..B). baseOctaveMidi: MIDI note of octave floor (60 = C4).
    static int degreeToMidi (Type t, int root, int degree, int baseOctaveMidi = 60)
    {
        const Def d = get (t);
        const int size   = (int) d.size;
        const int octave = degree >= 0 ? degree / size : (degree - size + 1) / size;
        int       idx    = degree % size;
        if (idx < 0) idx += size;

        int note = baseOctaveMidi + root + octave * 12 + (int) d.steps[idx];

        // Clamp to valid MIDI range defensively.
        if (note < 0)   note = 0;
        if (note > 127) note = 127;
        return note;
    }
};

} // namespace ephemeris
