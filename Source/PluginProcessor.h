#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

// EPHEMERIS — four-agent generative MIDI engine.
// Session 2 skeleton: a valid MIDI FX plugin that passes MIDI through
// and emits a periodic "heartbeat" note so we can verify the pipeline in Logic.

class EphemerisProcessor : public juce::AudioProcessor
{
public:
    EphemerisProcessor();

    // --- Core lifecycle -------------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // --- Plugin identity ------------------------------------------------
    const juce::String getName() const override { return "Ephemeris"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }

    // --- Editor (generic auto-generated UI for now) ---------------------
    juce::AudioProcessorEditor* createEditor() override
        { return new juce::GenericAudioProcessorEditor (*this); }
    bool hasEditor() const override { return true; }

    // --- Programs (unused boilerplate) ----------------------------------
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    // --- State ----------------------------------------------------------
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

private:
    // Heartbeat state — all plain values, nothing allocated on the audio thread.
    double sr = 44100.0;
    int    samplesUntilNextNote = 0;
    int    noteLengthSamples = 0;
    int    samplesUntilNoteOff = -1;   // -1 = no note pending off
    int    currentNote = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EphemerisProcessor)
};
