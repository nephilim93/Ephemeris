#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "ephemeris/Agent.h"

// EPHEMERIS plugin — thin JUCE adapter.
// Session 8: B gains a Relationship to A (mode, intensity, offset).

class EphemerisProcessor : public juce::AudioProcessor
{
public:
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
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static void addAgentParams (juce::AudioProcessorValueTreeState::ParameterLayout&,
                                const juce::String& prefix,
                                const juce::String& displayPrefix,
                                int defaultDivision, float defaultDensity,
                                int defaultOctave);

    struct AgentControls
    {
        std::atomic<float>* enabled   = nullptr;
        std::atomic<float>* division  = nullptr;
        std::atomic<float>* density   = nullptr;
        std::atomic<float>* gate      = nullptr;
        std::atomic<float>* range     = nullptr;
        std::atomic<float>* octave    = nullptr;
        std::atomic<float>* velocity  = nullptr;
        std::atomic<float>* velRandom = nullptr;
    };

    void bindAgent (AgentControls& c, const juce::String& prefix);
    void fillParams (ephemeris::AgentParams& p, const AgentControls& c, int channel);

    std::atomic<float>* pRoot   = nullptr;
    std::atomic<float>* pScale  = nullptr;
    std::atomic<float>* pDegree = nullptr;

    // B's relationship to A
    std::atomic<float>* pRelMode      = nullptr;
    std::atomic<float>* pRelIntensity = nullptr;
    std::atomic<float>* pRelOffset    = nullptr;

    AgentControls agentA, agentB;

    ephemeris::Ensemble  ensemble;
    ephemeris::EventList events;

    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EphemerisProcessor)
};
