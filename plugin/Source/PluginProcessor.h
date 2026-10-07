#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "ephemeris/Agent.h"

// EPHEMERIS plugin — four agents (ch 1..4), routable relationships,
// per-agent polyphony, custom editor (PluginEditor.h/.cpp).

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

    juce::AudioProcessorEditor* createEditor() override;   // in PluginEditor.cpp
    bool hasEditor() const override { return true; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // UI telemetry: note-on counters per agent, published after each block.
    float loopPhase() const { return loopPhaseValue.load (std::memory_order_relaxed); }

    uint32_t activityCount (int agent) const
        { return activity[(size_t) juce::jlimit (0, numAgents - 1, agent)].load (std::memory_order_relaxed); }

    // UI-selected focus (which sphere the band edits). UI thread only.
    int focusedAgent = 0;

    // --- Motivus: eight snapshots of every parameter, saved with the state.
    //     UI/message thread only (recall sets parameters via the host API).
    static constexpr int numSnapshots = 8;
    void storeSnapshot  (int slot);
    void recallSnapshot (int slot);
    void clearSnapshot  (int slot);
    bool hasSnapshot    (int slot) const;
    int  activeSnapshot() const;

private:
    struct AgentDefaults
    {
        const char* prefix;
        const char* display;
        bool  enabled;
        int   division;
        float density;
        int   octave;
        int   relSource;
        int   relMode;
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
        std::atomic<float>* poly         = nullptr;
        std::atomic<float>* overlap      = nullptr;
        std::atomic<float>* lfoRate      = nullptr;
        std::atomic<float>* lfoDepth     = nullptr;
        std::atomic<float>* vary         = nullptr;
        std::atomic<float>* chord        = nullptr;
        std::atomic<float>* inversion    = nullptr;
        std::atomic<float>* seventh      = nullptr;
        std::atomic<float>* relSource    = nullptr;
        std::atomic<float>* relMode      = nullptr;
        std::atomic<float>* relIntensity = nullptr;
        std::atomic<float>* relOffset    = nullptr;
    };

    void bindAgent (AgentControls& c, const juce::String& prefix);
    void fillParams (ephemeris::AgentParams& p, const AgentControls& c, int channel);

    std::atomic<float>* pRoot   = nullptr;
    std::atomic<float>* pScale  = nullptr;
    std::atomic<float>* pLoop   = nullptr;

    AgentControls controls[numAgents];

    ephemeris::Ensemble  ensemble;
    ephemeris::EventList events;
    std::array<std::atomic<uint32_t>, numAgents> activity {};
    std::atomic<float> loopPhaseValue { 0.0f };

    juce::ValueTree motivusTree();
    juce::ValueTree slotTree (int slot, bool create);

    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EphemerisProcessor)
};
