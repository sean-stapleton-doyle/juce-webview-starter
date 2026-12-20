#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"

namespace
{
    float gainFor (float decibels)
    {
        return juce::Decibels::decibelsToGain (decibels, params::minGainDb);
    }
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "PARAMETERS", params::createLayout()),
      gainDb (*state.getRawParameterValue (params::gain)),
      bypassed (*state.getRawParameterValue (params::bypass)),
      channelMode (*state.getRawParameterValue (params::channels))
{
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    gain.reset (sampleRate, 0.02);
    gain.setCurrentAndTargetValue (gainFor (gainDb.load()));
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet() == layouts.getMainOutputChannelSet();
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (auto channel = getTotalNumInputChannels(); channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    const auto numSamples = buffer.getNumSamples();
    gain.setTargetValue (gainFor (gainDb.load()));

    if (bypassed.load() >= 0.5f)
    {
        // Pass the input through untouched. The ramp jumps to the current
        // gain, so un-bypassing doesn't fade from an old value.
        gain.setCurrentAndTargetValue (gain.getTargetValue());
    }
    else if (buffer.getNumChannels() >= 2)
    {
        auto* left = buffer.getWritePointer (0);
        auto* right = buffer.getWritePointer (1);

        switch (static_cast<params::Channels> (juce::roundToInt (channelMode.load())))
        {
            case params::Channels::stereo:
                break;

            case params::Channels::mono:
                for (int i = 0; i < numSamples; ++i)
                    left[i] = right[i] = 0.5f * (left[i] + right[i]);
                break;

            case params::Channels::swap:
                for (int i = 0; i < numSamples; ++i)
                    std::swap (left[i], right[i]);
                break;
        }

        if (gain.isSmoothing())
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const auto g = gain.getNextValue();
                left[i] *= g;
                right[i] *= g;
            }
        }
        else
        {
            buffer.applyGain (gain.getTargetValue());
        }
    }

    for (int channel = 0; channel < juce::jmin (buffer.getNumChannels(), plugin::PeakMeter::numChannels); ++channel)
        outputMeter.record (channel, buffer.getMagnitude (channel, 0, numSamples));
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (const auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary (data, sizeInBytes); xml != nullptr && xml->hasTagName (state.state.getType()))
        state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorParameter* PluginProcessor::getBypassParameter() const
{
    return state.getParameter (params::bypass);
}

// The plugin's entry point: JUCE's wrappers call this to make an instance.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
