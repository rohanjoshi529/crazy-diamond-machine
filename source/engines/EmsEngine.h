#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "dsp/ems/EmsSynth.h"
#include <utility>
#include <vector>

namespace CrazyDiamondMachine
{
    /**
        "EMS" engine: VCS3 / Synthi AKS emulation. Bridges APVTS parameters to the
        Ems::EmsSynth DSP core.

        Parameter IDs are "layer<N>_ems_<key>"; pin-matrix IDs are
        "layer<N>_ems_pin_<source>_<destination>" and sequencer steps
        "layer<N>_ems_step<On|Pitch|Filter><1..16>". All are stable: never rename.
    */
    class EmsEngine final : public Engine
    {
    public:
        static juce::String paramIdPrefix (int layerIndex);
        static juce::String pinParamId (int layerIndex, int source, int destination);
        static juce::String stepParamId (int layerIndex, const char* kind, int step);
        static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex);

        juce::String getName() const override { return "EMS"; }
        void attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex) override;
        void prepare (double sampleRate, int maximumBlockSize) override;
        void reset() override;
        void setTransport (const Transport& t) override { synth.setTransport (t); }
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples) override;

    private:
        Ems::EmsSynth synth;
        Ems::Params params;
        std::vector<std::pair<std::atomic<float>*, float*>> bindings; // APVTS value -> params field
    };
}
