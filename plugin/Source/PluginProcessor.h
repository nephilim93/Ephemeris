#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "ephemeris/PulseEngine.h"

// EPHEMERIS plugin — thin JUCE adapter.
// Session 6 adds Range, Degree (pin), Velocity, and Vel Random parameters.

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

    std::atomic<float>* pDivision  = nullptr;
    std::atomic<float>* pDensity   = nullptr;
    std::atomic<float>* pGate      = nullptr;
    std::atomic<float>* pRoot      = nullptr;
    std::atomic<float>* pScale     = nullptr;
    std::atomic<float>* pRange     = nullptr;
    std::atomic<float>* pDegree    = nullptr;
    std::atomic<float>* pVelocity  = nullptr;
    std::atomic<float>* pVelRandom = nullptr;

    ephemeris::PulseEngine engine;
    ephemeris::EventList   events;

    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EphemerisProcessor)
};
