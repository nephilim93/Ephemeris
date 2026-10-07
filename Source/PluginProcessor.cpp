#include "PluginProcessor.h"
#include <cmath>

EphemerisProcessor::EphemerisProcessor()
    : AudioProcessor (BusesProperties())
{
}

void EphemerisProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    noteLengthSamples   = (int) (0.15 * sr);
    samplesUntilNoteOff = -1;
    currentNote         = -1;
    lastGridIndex       = -1;
}

void EphemerisProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& midi)
{
    buffer.clear();

    const int numSamples = buffer.getNumSamples() > 0 ? buffer.getNumSamples() : 512;

    // ---- 1. Ask the host where we are in musical time ------------------
    bool   playing = false;
    double bpm     = 120.0;
    double ppq     = 0.0;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            playing = pos->getIsPlaying();
            if (auto b = pos->getBpm())         bpm = *b;
            if (auto p = pos->getPpqPosition()) ppq = *p;
        }
    }

    if (! playing)
    {
        if (currentNote >= 0)
        {
            midi.addEvent (juce::MidiMessage::noteOff (1, currentNote), 0);
            currentNote = -1;
            samplesUntilNoteOff = -1;
        }
        lastGridIndex = -1;   // re-arm so restart lands cleanly on the grid
        return;
    }

    // ---- 2. Musical grid: eighth notes ---------------------------------
    const double gridPpq           = 0.5;                 // eighth note
    const double samplesPerQuarter = sr * 60.0 / bpm;
    const double ppqPerSample      = 1.0 / samplesPerQuarter;
    const double blockEndPpq       = ppq + numSamples * ppqPerSample;

    long gridIndex = (long) std::ceil (ppq / gridPpq - 1.0e-9);

    // ---- 3. Emit every grid point inside this buffer -------------------
    for (; gridIndex * gridPpq < blockEndPpq; ++gridIndex)
    {
        if (gridIndex == lastGridIndex)
            continue;

        const double eventPpq = gridIndex * gridPpq;
        int sampleOffset      = (int) std::round ((eventPpq - ppq) * samplesPerQuarter);
        sampleOffset          = juce::jlimit (0, numSamples - 1, sampleOffset);

        static const int pentatonic[] = { 60, 62, 64, 67, 69, 72 };
        const int note = pentatonic[juce::Random::getSystemRandom().nextInt (6)];

        if (currentNote >= 0)
            midi.addEvent (juce::MidiMessage::noteOff (1, currentNote), sampleOffset);

        midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 96), sampleOffset);
        currentNote         = note;
        samplesUntilNoteOff = noteLengthSamples;
        lastGridIndex       = gridIndex;
    }

    // ---- 4. Pending note-off ------------------------------------------
    if (samplesUntilNoteOff >= 0)
    {
        if (samplesUntilNoteOff < numSamples)
        {
            if (currentNote >= 0)
            {
                midi.addEvent (juce::MidiMessage::noteOff (1, currentNote),
                               samplesUntilNoteOff);
                currentNote = -1;
            }
            samplesUntilNoteOff = -1;
        }
        else
        {
            samplesUntilNoteOff -= numSamples;
        }
    }
}

void EphemerisProcessor::getStateInformation (juce::MemoryBlock&) {}
void EphemerisProcessor::setStateInformation (const void*, int) {}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EphemerisProcessor();
}
