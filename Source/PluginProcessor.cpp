#include "PluginProcessor.h"
#include <cmath>

// ---------------------------------------------------------------------------
// Parameter layout: declared once, owned by APVTS. IDs are permanent — they
// are how hosts store automation, so never rename them after release.
// ---------------------------------------------------------------------------
juce::AudioProcessorValueTreeState::ParameterLayout EphemerisProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "division", 1 },
        "Division",
        StringArray { "1/4", "1/8", "1/16", "1/8T", "1/16T" },
        1));                                          // default: 1/8

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "density", 1 },
        "Density",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f),
        70.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "gate", 1 },
        "Gate",
        NormalisableRange<float> (5.0f, 100.0f, 1.0f),
        60.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    return layout;
}

EphemerisProcessor::EphemerisProcessor()
    : AudioProcessor (BusesProperties()),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    pDivision = apvts.getRawParameterValue ("division");
    pDensity  = apvts.getRawParameterValue ("density");
    pGate     = apvts.getRawParameterValue ("gate");
}

void EphemerisProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    samplesUntilNoteOff = -1;
    currentNote         = -1;
    lastGridIndex       = -1;
    rng.setSeedRandomly();
}

void EphemerisProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& midi)
{
    buffer.clear();

    const int numSamples = buffer.getNumSamples() > 0 ? buffer.getNumSamples() : 512;

    // ---- 1. Read parameters (atomic loads — safe, lock-free) -----------
    static const double divisionPpq[] = { 1.0,        // 1/4
                                          0.5,        // 1/8
                                          0.25,       // 1/16
                                          1.0 / 3.0,  // 1/8T
                                          1.0 / 6.0 };// 1/16T
    const int    divIndex = juce::jlimit (0, 4, (int) pDivision->load());
    const double gridPpq  = divisionPpq[divIndex];
    const float  density  = pDensity->load() * 0.01f;   // 0..1
    const float  gate     = pGate->load()    * 0.01f;   // 0.05..1

    // ---- 2. Host position ----------------------------------------------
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
        lastGridIndex = -1;
        return;
    }

    // ---- 3. Grid math ---------------------------------------------------
    const double samplesPerQuarter = sr * 60.0 / bpm;
    const double ppqPerSample      = 1.0 / samplesPerQuarter;
    const double blockEndPpq       = ppq + numSamples * ppqPerSample;

    // Gate length in samples, derived from the division and tempo.
    const int gateSamples = juce::jmax (1,
        (int) (gridPpq * samplesPerQuarter * gate));

    long gridIndex = (long) std::ceil (ppq / gridPpq - 1.0e-9);

    // ---- 4. Fire grid points inside this buffer -------------------------
    for (; (double) gridIndex * gridPpq < blockEndPpq; ++gridIndex)
    {
        if (gridIndex == lastGridIndex)
            continue;

        lastGridIndex = gridIndex;   // consume the step even if density skips it

        // Density: probabilistic trigger. This one line is what turns a
        // metronome into something generative.
        if (rng.nextFloat() >= density)
            continue;

        const double eventPpq = (double) gridIndex * gridPpq;
        int sampleOffset      = (int) std::round ((eventPpq - ppq) * samplesPerQuarter);
        sampleOffset          = juce::jlimit (0, numSamples - 1, sampleOffset);

        static const int pentatonic[] = { 60, 62, 64, 67, 69, 72 };
        const int note = pentatonic[rng.nextInt (6)];

        if (currentNote >= 0)
            midi.addEvent (juce::MidiMessage::noteOff (1, currentNote), sampleOffset);

        midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 96), sampleOffset);
        currentNote         = note;
        samplesUntilNoteOff = gateSamples;
    }

    // ---- 5. Pending note-off --------------------------------------------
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

// ---------------------------------------------------------------------------
// State: APVTS serializes every parameter to XML. This is what makes presets
// and project recall work in every host, and it's free once parameters live
// in the tree.
// ---------------------------------------------------------------------------
void EphemerisProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void EphemerisProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EphemerisProcessor();
}
