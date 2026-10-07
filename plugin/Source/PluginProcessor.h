#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "ephemeris/Agent.h"

// EPHEMERIS plugin — thin JUCE adapter.
// Session 9: four agents (A..D on MIDI ch 1..4), each with a routable
// relationship (Source + Mode + Intensity + Offset).

class EphemerisProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numAgents = 4;

    EphemerisProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    const juce::String getName() const override { return "Ephemeris"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }

    juce::AudioProcessorEditor* createEditor() override
        { return new juce::GenericAudioProcessorEditor (*this); }
    bool hasEditor() const override { return true; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    struct AgentDefaults
    {
        const char* prefix;
        const char* display;
        bool  enabled;
        int   division;
        float density;
        int   octave;
        int   relSource;      // 0..3
        int   relMode;        // 0 Free, 1 Follow, 2 Contrary, 3 Shadow
    };

    static const AgentDefaults kDefaults[numAgents];

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct AgentControls
    {
        std::atomic<float>* enabled      = nullptr;
        std::atomic<float>* division     = nullptr;
        std::atomic<float>* density      = nullptr;
        std::atomic<float>* gate         = nullptr;
        std::atomic<float>* range        = nullptr;
        std::atomic<float>* octave       = nullptr;
        std::atomic<float>* velocity     = nullptr;
        std::atomic<float>* velRandom    = nullptr;
        std::atomic<float>* relSource    = nullptr;
        std::atomic<float>* relMode      = nullptr;
        std::atomic<float>* relIntensity = nullptr;
        std::atomic<float>* relOffset    = nullptr;
    };

    void bindAgent (AgentControls& c, const juce::String& prefix);
    void fillParams (ephemeris::AgentParams& p, const AgentControls& c, int channel);

    std::atomic<float>* pRoot   = nullptr;
    std::atomic<float>* pScale  = nullptr;
    std::atomic<float>* pDegree = nullptr;

    AgentControls controls[numAgents];

    ephemeris::Ensemble  ensemble;
    ephemeris::EventList events;

    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EphemerisProcessor)
};
