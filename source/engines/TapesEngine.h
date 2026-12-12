#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "dsp/tapes/TapeSampleLibrary.h"
#include "dsp/tapes/TapesSynth.h"
#include <utility>
#include <vector>

namespace CrazyDiamondMachine
{
    /**
        "Tapes" engine: Mellotron M400 / MkII-style tape instrument, synthesised or played
        from a folder of per-key WAV files loaded on a background thread.

        Parameter IDs are "layer<N>_tp_<key>" (stable, never rename). The sample folder is
        stored as the "layer<N>_tapes_folder" property of the plugin state, so it is saved
        with DAW projects and re-loaded when a project opens.
    */
    class TapesEngine final : public Engine
    {
    public:
        static juce::String paramIdPrefix (int layerIndex);
        static juce::Identifier folderPropertyId (int layerIndex);
        static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex);

        juce::String getName() const override { return "Tapes"; }
        void attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex) override;
        void onStateRestored() override;
        void prepare (double sampleRate, int maximumBlockSize) override;
        void reset() override;
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples) override;

        // Message thread (editor)
        void setSampleFolder (const juce::File& folder);
        juce::String getSampleFolder() const;
        juce::String getStatusText() const;

    private:
        Tapes::TapesSynth synth;
        Tapes::Params params;
        Tapes::TapeSampleLibrary library;
        std::vector<std::pair<std::atomic<float>*, float*>> bindings;

        juce::AudioProcessorValueTreeState* state = nullptr;
        int layer = 0;
    };
}
