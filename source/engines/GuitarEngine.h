#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "dsp/guitar/GuitarSynth.h"
#include <utility>
#include <vector>

namespace CrazyDiamondMachine
{
    /**
        "Guitar" engine: keyboard-played electric lead (Karplus-Strong Strat into a
        compressor, drive, clean-loud valve amp, 4x12 cabinet, tape echo and reverb).
        Parameter IDs are "layer<N>_gt_<key>" (stable, never rename).
    */
    class GuitarEngine final : public Engine
    {
    public:
        static juce::String paramIdPrefix (int layerIndex);
        static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex);

        /** Message thread: sets every Guitar parameter of a layer to a factory sub-preset. */
        static void applyPreset (juce::AudioProcessorValueTreeState& apvts, int layerIndex, Guitar::Preset preset);

        /** Full parameter IDs and values of a Guitar parameter set (for factory presets). */
        static std::vector<std::pair<juce::String, float>> getValues (int layerIndex, Guitar::Params values);

        juce::String getName() const override { return "Guitar"; }
        void attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex) override;
        void prepare (double sampleRate, int maximumBlockSize) override;
        void reset() override;
        void setTransport (const Transport& transport) override { synth.setTransport (transport); }
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples) override;

    private:
        Guitar::GuitarSynth synth;
        Guitar::Params params;
        std::vector<std::pair<std::atomic<float>*, float*>> bindings;
    };
}
