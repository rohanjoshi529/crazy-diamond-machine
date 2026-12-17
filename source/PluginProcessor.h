#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "layers/Layer.h"
#include "dsp/fx/FxChain.h"
#include <array>

namespace CrazyDiamondMachine
{
    namespace ParamIDs
    {
        /** Stable ID. NEVER rename. */
        inline const juce::String masterVolume { "master_volume" };
    }

    class PluginProcessor final : public juce::AudioProcessor
    {
    public:
        static constexpr int numLayers = 2;

        PluginProcessor();
        ~PluginProcessor() override;

        void prepareToPlay (double sampleRate, int samplesPerBlock) override;
        void releaseResources() override;
        bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
        using AudioProcessor::processBlock;

        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override { return true; }

        const juce::String getName() const override { return JucePlugin_Name; }
        bool acceptsMidi() const override { return true; }
        bool producesMidi() const override { return false; }
        bool isMidiEffect() const override { return false; }
        double getTailLengthSeconds() const override { return 8.0; } // echo and reverb tails

        int getNumPrograms() override { return 1; }
        int getCurrentProgram() override { return 0; }
        void setCurrentProgram (int) override {}
        const juce::String getProgramName (int) override { return {}; }
        void changeProgramName (int, const juce::String&) override {}

        void getStateInformation (juce::MemoryBlock& destData) override;
        void setStateInformation (const void* data, int sizeInBytes) override;

        juce::AudioProcessorValueTreeState& getState() noexcept { return apvts; }
        Layer& getLayer (int layerIndex) noexcept { return *layers[(size_t) layerIndex]; }

    private:
        static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

        std::array<std::unique_ptr<Layer>, numLayers> layers;
        juce::AudioProcessorValueTreeState apvts;
        std::atomic<float>* masterVolumeParam = nullptr;
        juce::SmoothedValue<float> masterGain;
        Fx::FxChain fxChain;
        Fx::Params fxParams;
        std::vector<std::pair<std::atomic<float>*, float*>> fxBindings;
        int maxChunkSize = 0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
    };
}
