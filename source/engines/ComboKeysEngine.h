#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "dsp/combo/ComboSynth.h"
#include <utility>
#include <vector>

namespace CrazyDiamondMachine
{
    /**
        "Combo Keys" engine: LOWREY home organ, SOLINA string ensemble, COMBO drawbar organ.
        Parameter IDs are "layer<N>_ck_<key>" (stable, never rename).
    */
    class ComboKeysEngine final : public Engine
    {
    public:
        static juce::String paramIdPrefix (int layerIndex);
        static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex);

        juce::String getName() const override { return "Combo Keys"; }
        void attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex) override;
        void prepare (double sampleRate, int maximumBlockSize) override;
        void reset() override;
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples) override;

    private:
        Combo::ComboSynth synth;
        Combo::Params params;
        std::vector<std::pair<std::atomic<float>*, float*>> bindings;
    };
}
