#include "PluginProcessor.h"

const EphemerisProcessor::AgentDefaults EphemerisProcessor::kDefaults[] =
{
    { "A_", "A", true,  1, 70.0f,  0, 1, 0 },
    { "B_", "B", true,  2, 35.0f,  1, 0, 1 },
    { "C_", "C", false, 0, 25.0f, -1, 0, 2 },
    { "D_", "D", false, 1, 40.0f,  1, 1, 3 },
};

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
        ParameterID { "loop", 1 },
        "Loop",
        StringArray { "Off", "1 bar", "2 bars", "4 bars", "8 bars" },
        0));

    for (const auto& d : kDefaults)
    {
        const String prefix  = d.prefix;
        const String display = d.display;

        layout.add (std::make_unique<AudioParameterBool> (
            ParameterID { prefix + "enabled", 1 },
            display + " On", d.enabled));

        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { prefix + "division", 1 },
            display + " Division",
            StringArray { "1/4", "1/8", "1/16", "1/8T", "1/16T" },
            d.division));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { prefix + "density", 1 },
            display + " Density",
            NormalisableRange<float> (0.0f, 100.0f, 1.0f),
            d.density,
            AudioParameterFloatAttributes().withLabel ("%")));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { prefix + "gate", 1 },
            display + " Gate",
            NormalisableRange<float> (5.0f, 100.0f, 1.0f),
            60.0f,
            AudioParameterFloatAttributes().withLabel ("%")));

        layout.add (std::make_unique<AudioParameterInt> (
            ParameterID { prefix + "range", 1 },
            display + " Range",
            1, 14, 8,
            AudioParameterIntAttributes().withLabel ("degrees")));

        layout.add (std::make_unique<AudioParameterInt> (
            ParameterID { prefix + "octave", 1 },
            display + " Octave",
            -2, 2, d.octave));

        layout.add (std::make_unique<AudioParameterInt> (
            ParameterID { prefix + "velocity", 1 },
            display + " Velocity",
            1, 127, 96));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { prefix + "velrandom", 1 },
            display + " Vel Random",
            NormalisableRange<float> (0.0f, 100.0f, 1.0f),
            20.0f,
            AudioParameterFloatAttributes().withLabel ("%")));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { prefix + "poly", 1 },
            display + " Poly",
            NormalisableRange<float> (0.0f, 100.0f, 1.0f),
            0.0f,
            AudioParameterFloatAttributes().withLabel ("%")));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { prefix + "overlap", 1 },
            display + " Overlap",
            NormalisableRange<float> (0.0f, 100.0f, 1.0f),
            0.0f,
            AudioParameterFloatAttributes().withLabel ("%")));

        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { prefix + "lforate", 1 },
            display + " LFO Rate",
            StringArray { "1/2 bar", "1 bar", "2 bars", "4 bars", "8 bars" },
            1));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { prefix + "lfodepth", 1 },
            display + " LFO Depth",
            NormalisableRange<float> (0.0f, 100.0f, 1.0f),
            0.0f,
            AudioParameterFloatAttributes().withLabel ("%")));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { prefix + "vary", 1 },
            display + " Vary",
            NormalisableRange<float> (0.0f, 100.0f, 1.0f),
            0.0f,
            AudioParameterFloatAttributes().withLabel ("%")));

        // Chord degree, ordered around the circle of fifths so adjacent
        // choices are harmonically adjacent.
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { prefix + "chord", 1 },
            display + " Chord",
            StringArray { "Off", "I", "V", "II", "VI", "III", "VII", "IV" },
            0));

        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { prefix + "inversion", 1 },
            display + " Inversion",
            StringArray { "Root", "1st", "2nd" },
            0));

        layout.add (std::make_unique<AudioParameterBool> (
            ParameterID { prefix + "seventh", 1 },
            display + " 7th", false));

        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { prefix + "relsource", 1 },
            display + " Source",
            StringArray { "A", "B", "C", "D" },
            d.relSource));

        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { prefix + "relmode", 1 },
            display + " Relationship",
            StringArray { "Free", "Follow", "Contrary", "Shadow" },
            d.relMode));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { prefix + "relintensity", 1 },
            display + " Rel Intensity",
            NormalisableRange<float> (0.0f, 100.0f, 1.0f),
            60.0f,
            AudioParameterFloatAttributes().withLabel ("%")));

        layout.add (std::make_unique<AudioParameterInt> (
            ParameterID { prefix + "reloffset", 1 },
            display + " Rel Offset",
            -7, 7, 2,
            AudioParameterIntAttributes().withLabel ("degrees")));
    }

    return layout;
}

EphemerisProcessor::EphemerisProcessor()
    : AudioProcessor (BusesProperties()),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    pRoot   = apvts.getRawParameterValue ("root");
    pScale  = apvts.getRawParameterValue ("scale");
    pLoop   = apvts.getRawParameterValue ("loop");

    for (int i = 0; i < numAgents; ++i)
        bindAgent (controls[i], kDefaults[i].prefix);
}

void EphemerisProcessor::bindAgent (AgentControls& c, const juce::String& prefix)
{
    c.enabled      = apvts.getRawParameterValue (prefix + "enabled");
    c.division     = apvts.getRawParameterValue (prefix + "division");
    c.density      = apvts.getRawParameterValue (prefix + "density");
    c.gate         = apvts.getRawParameterValue (prefix + "gate");
    c.range        = apvts.getRawParameterValue (prefix + "range");
    c.octave       = apvts.getRawParameterValue (prefix + "octave");
    c.velocity     = apvts.getRawParameterValue (prefix + "velocity");
    c.velRandom    = apvts.getRawParameterValue (prefix + "velrandom");
    c.poly         = apvts.getRawParameterValue (prefix + "poly");
    c.overlap      = apvts.getRawParameterValue (prefix + "overlap");
    c.lfoRate      = apvts.getRawParameterValue (prefix + "lforate");
    c.lfoDepth     = apvts.getRawParameterValue (prefix + "lfodepth");
    c.vary         = apvts.getRawParameterValue (prefix + "vary");
    c.chord        = apvts.getRawParameterValue (prefix + "chord");
    c.inversion    = apvts.getRawParameterValue (prefix + "inversion");
    c.seventh      = apvts.getRawParameterValue (prefix + "seventh");
    c.relSource    = apvts.getRawParameterValue (prefix + "relsource");
    c.relMode      = apvts.getRawParameterValue (prefix + "relmode");
    c.relIntensity = apvts.getRawParameterValue (prefix + "relintensity");
    c.relOffset    = apvts.getRawParameterValue (prefix + "reloffset");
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
    p.polyphony    = c.poly->load() * 0.01f;
    p.overlap      = c.overlap->load() * 0.01f;
    p.channel      = channel;

    static const double lfoPeriods[] = { 2.0, 4.0, 8.0, 16.0, 32.0 };   // in quarter notes
    p.lfoPeriodPpq = lfoPeriods[juce::jlimit (0, 4, (int) c.lfoRate->load())];
    p.lfoDepth     = c.lfoDepth->load() * 0.01f;
    p.vary         = c.vary->load() * 0.01f;

    // Choice order: Off, I, V, II, VI, III, VII, IV  ->  degree index
    static const int chordDegreeMap[] = { -1, 0, 4, 1, 5, 2, 6, 3 };
    p.chordDegree  = chordDegreeMap[juce::jlimit (0, 7, (int) c.chord->load())];
    p.inversion    = juce::jlimit (0, 2, (int) c.inversion->load());
    p.seventh      = c.seventh->load() >= 0.5f;

    p.relSource    = juce::jlimit (0, numAgents - 1, (int) c.relSource->load());
    p.relMode      = (ephemeris::RelMode) juce::jlimit (0, 3, (int) c.relMode->load());
    p.relIntensity = c.relIntensity->load() * 0.01f;
    p.relOffset    = juce::jlimit (-7, 7, (int) c.relOffset->load());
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
    static const int loopBarsTable[] = { 0, 1, 2, 4, 8 };
    g.loopBars     = loopBarsTable[juce::jlimit (0, 4, (int) pLoop->load())];

    ephemeris::AgentParams params[numAgents];
    for (int i = 0; i < numAgents; ++i)
        fillParams (params[i], controls[i], i + 1);

    ensemble.process (t, g, params, numAgents, events);

    for (int i = 0; i < numAgents; ++i)
        activity[(size_t) i].store (ensemble.agent (i).noteCount(), std::memory_order_relaxed);
    loopPhaseValue.store (ensemble.loopPhase(), std::memory_order_relaxed);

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

// ---------------------------------------------------------------------------
// Motivus — snapshots live inside the APVTS state tree so they persist with
// the project and travel with presets.
// ---------------------------------------------------------------------------
juce::ValueTree EphemerisProcessor::motivusTree()
{
    return apvts.state.getOrCreateChildWithName ("MOTIVUS", nullptr);
}

juce::ValueTree EphemerisProcessor::slotTree (int slot, bool create)
{
    auto m = motivusTree();
    for (int i = 0; i < m.getNumChildren(); ++i)
        if ((int) m.getChild (i).getProperty ("slot", -1) == slot)
            return m.getChild (i);

    if (! create) return {};
    juce::ValueTree t ("SLOT");
    t.setProperty ("slot", slot, nullptr);
    m.addChild (t, -1, nullptr);
    return t;
}

void EphemerisProcessor::storeSnapshot (int slot)
{
    if (slot < 0 || slot >= numSnapshots) return;
    auto t = slotTree (slot, true);
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            t.setProperty (rp->paramID, rp->getValue(), nullptr);
    motivusTree().setProperty ("active", slot, nullptr);
}

void EphemerisProcessor::recallSnapshot (int slot)
{
    auto t = slotTree (slot, false);
    if (! t.isValid()) return;
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (t.hasProperty (rp->paramID))
                rp->setValueNotifyingHost ((float) t.getProperty (rp->paramID));
    motivusTree().setProperty ("active", slot, nullptr);
}

void EphemerisProcessor::clearSnapshot (int slot)
{
    auto t = slotTree (slot, false);
    if (t.isValid()) motivusTree().removeChild (t, nullptr);
    if (activeSnapshot() == slot) motivusTree().setProperty ("active", -1, nullptr);
}

bool EphemerisProcessor::hasSnapshot (int slot) const
{
    auto m = apvts.state.getChildWithName ("MOTIVUS");
    for (int i = 0; i < m.getNumChildren(); ++i)
        if ((int) m.getChild (i).getProperty ("slot", -1) == slot) return true;
    return false;
}

int EphemerisProcessor::activeSnapshot() const
{
    return (int) apvts.state.getChildWithName ("MOTIVUS").getProperty ("active", -1);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EphemerisProcessor();
}
