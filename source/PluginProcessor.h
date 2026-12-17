#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "ParameterLayout.h"
#include "layers/Layer.h"
#include "dsp/fx/FxChain.h"
#include "presets/PresetManager.h"
#include <array>

namespace CrazyDiamondMachine
{
    class PluginProcessor final : public juce::AudioProcessor,
                                  private juce::Timer
    {
    public:
        static constexpr int numLayers = layerCount;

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
        PresetManager& getPresetManager() noexcept { return *presets; }

        /**
            Message thread: applies a preset load that is waiting for the audio to fade out, once
            it has (or after a timeout, or at once if audio isn't running). A timer calls this;
            it is public so tests can drive it without a message loop.
        */
        void servicePendingStateChange();

        /** Fade applied around preset changes and host state loads (out, swap, back in). */
        static constexpr double stateFadeSeconds = 0.005;

    private:
        std::array<std::unique_ptr<Layer>, numLayers> layers;
        juce::AudioProcessorValueTreeState apvts;
        std::atomic<float>* masterVolumeParam = nullptr;
        juce::SmoothedValue<float> masterGain;
        Fx::FxChain fxChain;
        Fx::Params fxParams;
        std::vector<std::pair<std::atomic<float>*, float*>> fxBindings;
        int maxChunkSize = 0;

        void timerCallback() override { servicePendingStateChange(); }
        void requestStateChange (std::function<void()> apply);
        void resetSound() noexcept;

        // Preset / state changes: message thread requests a mute, the audio thread fades out and
        // acknowledges, the change is applied, and the audio thread resets the voices and fades in.
        std::function<void()> pendingApply;  // message thread only
        juce::uint32 pendingSince = 0;        // message thread only
        std::atomic<bool> muteRequested { false }, audioMuted { false }, restartRequested { false };
        std::atomic<juce::uint32> lastBlockTime { 0 };
        std::atomic<bool> prepared { false };
        float stateFadeGain = 1.0f, stateFadeStep = 1.0f; // audio thread only
        std::unique_ptr<PresetManager> presets; // message thread only

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
    };
}
