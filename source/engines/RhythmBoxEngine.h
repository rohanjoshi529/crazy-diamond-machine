#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "dsp/rhythm/RhythmSynth.h"
#include <utility>
#include <vector>

namespace CrazyDiamondMachine
{
    /**
        "Rhythm Box" engine: CR-78-style drum voices with a 16-step pattern player.
        Parameter IDs are "layer<N>_rb_<key>" (stable, never rename); the user pattern is
        "layer<N>_rb_u_<voice>_<step 1-16>".
    */
    class RhythmBoxEngine final : public Engine
    {
    public:
        static juce::String paramIdPrefix (int layerIndex);
        static juce::String userStepId (int layerIndex, int voice, int step);
        static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex);

        // Message thread (UI buttons)
        static void applyMamaSetup (juce::AudioProcessorValueTreeState& apvts, int layerIndex);
        static void copyPatternToUser (juce::AudioProcessorValueTreeState& apvts, int layerIndex);

        /** Full parameter IDs and values of a Rhythm Box parameter set (for factory presets). */
        static std::vector<std::pair<juce::String, float>> getValues (int layerIndex, Rhythm::Params values);

        juce::String getName() const override { return "Rhythm Box"; }
        void attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex) override;
        void prepare (double sampleRate, int maximumBlockSize) override;
        void reset() override;
        void setTransport (const Transport& transport) override { synth.setTransport (transport); }
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples) override;

    private:
        Rhythm::RhythmSynth synth;
        Rhythm::Params params;
        std::vector<std::pair<std::atomic<float>*, float*>> bindings;
    };
}
