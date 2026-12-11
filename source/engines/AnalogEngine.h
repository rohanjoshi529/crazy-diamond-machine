#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "dsp/analog/AnalogSynth.h"
#include <vector>

namespace CrazyDiamondMachine
{
    /**
        "Analog" engine: virtual-analog subtractive synth with MINI / ARP / PROPHET models.
        This class only bridges APVTS parameters to the AnalogSynth DSP core.

        Parameter IDs are "layer<N>_an_<key>" (see AnalogEngine.cpp). They are stable:
        never rename or remove a key, only append new ones.
    */
    class AnalogEngine final : public Engine
    {
    public:
        static juce::String paramIdPrefix (int layerIndex);
        static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex);

        juce::String getName() const override { return "Analog"; }
        void attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex) override;
        void prepare (double sampleRate, int maximumBlockSize) override;
        void reset() override;
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples) override;

    private:
        Analog::AnalogSynth synth;
        Analog::Params params;
        std::vector<std::atomic<float>*> paramPointers; // same order as the spec table
    };
}
