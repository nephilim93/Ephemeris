#include "PluginProcessor.h"

EphemerisProcessor::EphemerisProcessor()
    : AudioProcessor (BusesProperties()) // MIDI effect: no audio buses needed
{
}

void EphemerisProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    sr = sampleRate;
    samplesUntilNextNote = 0;                       // fire immediately on play
    noteLengthSamples = (int) (0.15 * sr);          // 150 ms notes
    samplesUntilNoteOff = -1;
    currentNote = -1;
}

void EphemerisProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& midi)
{
    buffer.clear(); // MIDI effect: no audio

    // Only generate while the host transport is playing.
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            hostPlaying = pos->getIsPlaying();

    const int numSamples = buffer.getNumSamples() > 0 ? buffer.getNumSamples()
                                                      : 512; // some MIDI FX hosts pass 0-sample buffers

    if (! hostPlaying)
    {
        // Make sure we never leave a note hanging when transport stops.
        if (currentNote >= 0)
        {
            midi.addEvent (juce::MidiMessage::noteOff (1, currentNote), 0);
            currentNote = -1;
            samplesUntilNoteOff = -1;
        }
        return; // incoming MIDI still passes through untouched
    }

    // Heartbeat: one random pentatonic note every 500 ms.
    const int interval = (int) (0.5 * sr);

    for (int i = 0; i < numSamples; ++i)
    {
        if (samplesUntilNextNote <= 0)
        {
            static const int pentatonic[] = { 60, 62, 64, 67, 69, 72 };
            const int note = pentatonic[(int) (juce::Random::getSystemRandom()
                                                   .nextInt (6))];

            if (currentNote >= 0)
                midi.addEvent (juce::MidiMessage::noteOff (1, currentNote), i);

            midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 96), i);
            currentNote = note;
            samplesUntilNoteOff = noteLengthSamples;
            samplesUntilNextNote = interval;
        }

        if (samplesUntilNoteOff == 0 && currentNote >= 0)
        {
            midi.addEvent (juce::MidiMessage::noteOff (1, currentNote), i);
            currentNote = -1;
        }

        --samplesUntilNextNote;
        if (samplesUntilNoteOff >= 0)
            --samplesUntilNoteOff;
    }
}

void EphemerisProcessor::getStateInformation (juce::MemoryBlock& /*destData*/)
{
    // No parameters yet — Session 4 adds APVTS state here.
}

void EphemerisProcessor::setStateInformation (const void*, int)
{
}

// JUCE entry point
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EphemerisProcessor();
}
