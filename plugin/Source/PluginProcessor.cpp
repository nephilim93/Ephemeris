#include "PluginProcessor.h"

juce::AudioProcessorValueTreeState::ParameterLayout EphemerisProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "division", 1 },
        "Division",
        StringArray { "1/4", "1/8", "1/16", "1/8T", "1/16T" },
        1));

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

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "root", 1 },
        "Root",
        StringArray { "C", "C#", "D", "D#", "E", "F",
                      "F#", "G", "G#", "A", "A#", "B" },
        0));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "scale", 1 },
        "Scale",
        StringArray { "Major", "Minor", "Dorian", "Mixolydian",
                      "Pent Major", "Pent Minor", "Whole Tone" },
        4));

    // --- Session 6 ------------------------------------------------------
    layout.add (std::make_unique<AudioParameterInt> (
        ParameterID { "range", 1 },
        "Range",
        1, 14, 8,
        AudioParameterIntAttributes().withLabel ("degrees")));

    // Degree pin: "Random" = normal generative behavior; a number pins
    // every note to that scale degree (testing / drone aid).
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "degree", 1 },
        "Degree",
        StringArray { "Random", "0", "1", "2", "3", "4", "5", "6",
                      "7", "8", "9", "10", "11", "12", "13" },
        0));

    layout.add (std::make_unique<AudioParameterInt> (
        ParameterID { "velocity", 1 },
        "Velocity",
        1, 127, 96));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "velrandom", 1 },
        "Vel Random",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f),
        20.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    return layout;
}

EphemerisProcessor::EphemerisProcessor()
    : AudioProcessor (BusesProperties()),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    pDivision  = apvts.getRawParameterValue ("division");
    pDensity   = apvts.getRawParameterValue ("density");
    pGate      = apvts.getRawParameterValue ("gate");
    pRoot      = apvts.getRawParameterValue ("root");
    pScale     = apvts.getRawParameterValue ("scale");
    pRange     = apvts.getRawParameterValue ("range");
    pDegree    = apvts.getRawParameterValue ("degree");
    pVelocity  = apvts.getRawParameterValue ("velocity");
    pVelRandom = apvts.getRawParameterValue ("velrandom");
}

void EphemerisProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    engine.reset ((uint64_t) juce::Time::currentTimeMillis());
}

void EphemerisProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& midi)
{
    buffer.clear();

    ephemeris::BlockContext ctx;
    ctx.sampleRate = sr;
    ctx.numSamples = buffer.getNumSamples() > 0 ? buffer.getNumSamples() : 512;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            ctx.playing = pos->getIsPlaying();
            if (auto b = pos->getBpm())         ctx.bpm         = *b;
            if (auto p = pos->getPpqPosition()) ctx.ppqPosition = *p;
        }
    }

    static const double divisionPpq[] = { 1.0, 0.5, 0.25, 1.0 / 3.0, 1.0 / 6.0 };
    const int divIndex = juce::jlimit (0, 4, (int) pDivision->load());
    ctx.gridPpq = divisionPpq[divIndex];
    ctx.density = pDensity->load() * 0.01f;
    ctx.gate    = pGate->load()    * 0.01f;

    ctx.rootNote  = juce::jlimit (0, 11, (int) pRoot->load());
    ctx.scaleType = (ephemeris::Scale::Type)
                        juce::jlimit (0, ephemeris::Scale::numTypes - 1,
                                      (int) pScale->load());

    ctx.degreeSpan   = juce::jlimit (1, 14, (int) pRange->load());
    ctx.pinnedDegree = ((int) pDegree->load()) - 1;   // choice 0 = Random = -1
    ctx.baseVelocity = juce::jlimit (1, 127, (int) pVelocity->load());
    ctx.velRandom    = pVelRandom->load() * 0.01f;

    engine.process (ctx, events);

    for (int i = 0; i < events.count; ++i)
    {
        const auto& e = events.events[(size_t) i];
        if (e.type == ephemeris::MidiEvent::Type::NoteOn)
            midi.addEvent (juce::MidiMessage::noteOn  (1, e.note, e.velocity),
                           e.sampleOffset);
        else
            midi.addEvent (juce::MidiMessage::noteOff (1, e.note), e.sampleOffset);
    }
}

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
