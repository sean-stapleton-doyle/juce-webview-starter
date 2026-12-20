#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PeakMeter.h"

//==============================================================================
// The example effect: stereo gain, with a choice of stereo, mono or swapped
// channels, and a bypass. Replace processBlock with your own processing.
//==============================================================================
class PluginProcessor : public juce::AudioProcessor
{
public:
    PluginProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Lets the host's own bypass button drive the bypass parameter.
    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return state; }
    plugin::PeakMeter& getOutputMeter() noexcept { return outputMeter; }

private:
    juce::AudioProcessorValueTreeState state;

    std::atomic<float>& gainDb;
    std::atomic<float>& bypassed;
    std::atomic<float>& channelMode;

    // Ramps gain changes over 20 ms, so moving the knob doesn't click.
    juce::SmoothedValue<float> gain;

    plugin::PeakMeter outputMeter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
