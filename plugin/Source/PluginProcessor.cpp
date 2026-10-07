#include "PluginProcessor.h"

void EphemerisProcessor::addAgentParams (
        juce::AudioProcessorValueTreeState::ParameterLayout& layout,
        const juce::String& prefix, const juce::String& displayPrefix,
        int defaultDivision, float defaultDensity, int defaultOctave)
{
    using namespace juce;

    layout.add (std::make_unique<AudioParameterBool> (
        ParameterID { prefix + "enabled", 1 },
        displayPrefix + " On", true));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { prefix + "division", 1 },
        displayPrefix + " Division",
        StringArray { "1/4", "1/8", "1/16", "1/8T", "1/16T" },
        defaultDivision));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { prefix + "density", 1 },
        displayPrefix + " Density",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f),
        defaultDensity,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { prefix + "gate", 1 },
        "" + displayPrefix + " Gate",
        NormalisableRange<float> (5.0f, 100.0f, 1.0f),
        60.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterInt> (
        ParameterID { prefix + "range", 1 },
        displayPrefix + " Range",
        1, 14, 8,
        AudioParameterIntAttributes().withLabel ("degrees")));

    layout.add (std::make_unique<AudioParameterInt> (
        ParameterID { prefix + "octave", 1 },
        displayPrefix + " Octave",
        -2, 2, defaultOctave));

    layout.add (std::make_unique<AudioParameterInt> (
        ParameterID { prefix + "velocity", 1 },
        displayPrefix + " Velocity",
        1, 127, 96));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { prefix + "velrandom", 1 },
        displayPrefix + " Vel Random",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f),
        20.0f,
        AudioParameterFloatAttributes().withLabel ("%")));
}

juce::AudioProcessorValueTreeState::ParameterLayout EphemerisProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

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

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "degree", 1 },
        "Degree Pin",
        StringArray { "Random", "0", "1", "2", "3", "4", "5", "6",
                      "7", "8", "9", "10", "11", "12", "13" },
        0));

    addAgentParams (layout, "A_", "A", 1, 70.0f, 0);
    addAgentParams (layout, "B_", "B", 2, 35.0f, 1);

    // --- B's relationship to A (Session 8) -------------------------------
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "B_relmode", 1 },
        "B Relationship",
        StringArray { "Free", "Follow", "Contrary", "Shadow" },
        1));                                        // default: Follow

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "B_relintensity", 1 },
        "B Rel Intensity",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f),
        60.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterInt> (
        ParameterID { "B_reloffset", 1 },
        "B Rel Offset",
        -7, 7, 2,
        AudioParameterIntAttributes().withLabel ("degrees")));

    return layout;
}

EphemerisProcessor::EphemerisProcessor()
    : AudioProcessor (BusesProperties()),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    pRoot   = apvts.getRawParameterValue ("root");
    pScale  = apvts.getRawParameterValue ("scale");
    pDegree = apvts.getRawParameterValue ("degree");

    pRelMode      = apvts.getRawParameterValue ("B_relmode");
    pRelIntensity = apvts.getRawParameterValue ("B_relintensity");
    pRelOffset    = apvts.getRawParameterValue ("B_reloffset");

    bindAgent (agentA, "A_");
    bindAgent (agentB, "B_");
}

void EphemerisProcessor::bindAgent (AgentControls& c, const juce::String& prefix)
{
    c.enabled   = apvts.getRawParameterValue (prefix + "enabled");
    c.division  = apvts.getRawParameterValue (prefix + "division");
    c.density   = apvts.getRawParameterValue (prefix + "density");
    c.gate      = apvts.getRawParameterValue (prefix + "gate");
    c.range     = apvts.getRawParameterValue (prefix + "range");
    c.octave    = apvts.getRawParameterValue (prefix + "octave");
    c.velocity  = apvts.getRawParameterValue (prefix + "velocity");
    c.velRandom = apvts.getRawParameterValue (prefix + "velrandom");
}

void EphemerisProcessor::fillParams (ephemeris::AgentParams& p,
                                     const AgentControls& c, int channel)
{
    static const double divisionPpq[] = { 1.0, 0.5, 0.25, 1.0 / 3.0, 1.0 / 6.0 };

    p.enabled      = c.enabled->load() >= 0.5f;
    p.gridPpq      = divisionPpq[juce::jlimit (0, 4, (int) c.division->load())];
    p.density      = c.density->load() * 0.01f;
    p.gate         = c.gate->load()    * 0.01f;
    p.degreeSpan   = juce::jlimit (1, 14, (int) c.range->load());
    p.octaveOffset = juce::jlimit (-2, 2, (int) c.octave->load());
    p.baseVelocity = juce::jlimit (1, 127, (int) c.velocity->load());
    p.velRandom    = c.velRandom->load() * 0.01f;
    p.channel      = channel;
}

void EphemerisProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    ensemble.reset ((uint64_t) juce::Time::currentTimeMillis());
}

void EphemerisProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& midi)
{
    buffer.clear();

    ephemeris::Transport t;
    t.sampleRate = sr;
    t.numSamples = buffer.getNumSamples() > 0 ? buffer.getNumSamples() : 512;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            t.playing = pos->getIsPlaying();
            if (auto b = pos->getBpm())         t.bpm         = *b;
            if (auto p = pos->getPpqPosition()) t.ppqPosition = *p;
        }
    }

    ephemeris::GlobalMusic g;
    g.rootNote     = juce::jlimit (0, 11, (int) pRoot->load());
    g.scaleType    = (ephemeris::Scale::Type)
                         juce::jlimit (0, ephemeris::Scale::numTypes - 1,
                                       (int) pScale->load());
    g.pinnedDegree = ((int) pDegree->load()) - 1;

    ephemeris::AgentParams params[2];
    fillParams (params[0], agentA, 1);
    fillParams (params[1], agentB, 2);

    params[1].relMode = (ephemeris::RelMode)
                            juce::jlimit (0, 3, (int) pRelMode->load());
    params[1].relIntensity = pRelIntensity->load() * 0.01f;
    params[1].relOffset    = juce::jlimit (-7, 7, (int) pRelOffset->load());

    ensemble.process (t, g, params, 2, events);

    for (int i = 0; i < events.count; ++i)
    {
        const auto& e = events.events[(size_t) i];
        if (e.type == ephemeris::MidiEvent::Type::NoteOn)
            midi.addEvent (juce::MidiMessage::noteOn  (e.channel, e.note, e.velocity),
                           e.sampleOffset);
        else
            midi.addEvent (juce::MidiMessage::noteOff (e.channel, e.note),
                           e.sampleOffset);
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
