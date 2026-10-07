#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

// EPHEMERIS — four-agent generative MIDI engine.
// Session 4: host-automatable parameters via APVTS (Division, Density, Gate)
// with state save/load.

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

    // Public so a future custom editor can attach knobs to it.
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Cached raw-value pointers (atomic floats owned by APVTS).
    // Reading these on the audio thread is lock-free and allocation-free.
    std::atomic<float>* pDivision = nullptr;   // choice index
    std::atomic<float>* pDensity  = nullptr;   // 0..100 (%)
    std::atomic<float>* pGate     = nullptr;   // 5..100 (% of division)

    double sr = 44100.0;
    int    samplesUntilNoteOff = -1;
    int    currentNote = -1;
    long   lastGridIndex = -1;

    juce::Random rng;   // per-instance RNG; audio thread only

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EphemerisProcessor)
};
