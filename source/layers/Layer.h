#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "engines/Engine.h"
#include <memory>
#include <vector>

namespace CrazyDiamondMachine
{
    /** Stable parameter IDs. NEVER rename these: saved projects and automation refer to them. */
    namespace LayerParamIDs
    {
        juce::String enabled (int layerIndex);
        juce::String engine  (int layerIndex);
        juce::String volume  (int layerIndex);
        juce::String pan     (int layerIndex);
        juce::String keyLow  (int layerIndex);
        juce::String keyHigh (int layerIndex);
    }

    /**
        One layer slot: hosts one active engine (chosen by a parameter) plus volume,
        pan and a key range for splits.

        Every available engine is instantiated up front, so switching engines on the
        audio thread only flips an index; no allocation happens in process().
    */
    class Layer
    {
    public:
        explicit Layer (int layerIndex);

        /** Adds this layer's parameters to the layout (called before the APVTS exists). */
        static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex);

        /** Caches raw parameter pointers. Call once, after the APVTS has been built. */
        void attachToParameters (juce::AudioProcessorValueTreeState& apvts);

        void prepare (double sampleRate, int maximumBlockSize);
        void reset();

        /** Message thread: tells every engine the plugin state was replaced. */
        void onStateRestored();

        /** Message thread: the engine at a registry index (nullptr if out of range). */
        Engine* getEngine (int engineIndex) const noexcept
        {
            return engineIndex >= 0 && engineIndex < (int) engines.size() ? engines[(size_t) engineIndex].get() : nullptr;
        }

        /** Engine-switch fade-out time. */
        static constexpr double switchFadeSeconds = 0.01;

        /** The longest chunk process() can handle in one call (== prepared block size). */
        int getMaxChunkSize() const noexcept { return scratch.getNumSamples(); }

        /**
            Renders this layer for output samples [startSample, startSample + numSamples)
            and ADDS the result into output. Only MIDI events inside that range are used.
            numSamples must be <= getMaxChunkSize(). Real-time safe.
        */
        void process (juce::AudioBuffer<float>& output, int startSample, int numSamples,
                      const juce::MidiBuffer& midi, const Transport& transport);

    private:
        const int index;
        double preparedSampleRate = 44100.0;
        std::vector<std::unique_ptr<Engine>> engines;
        int currentEngine = 0;
        bool wasEnabled = true;

        // Click-free switching: the outgoing engine (after an engine change or the layer being
        // switched off) keeps rendering, with no new MIDI, under a short fade, then is reset.
        void startFadeOut (int engineIndex) noexcept;
        void finishFadeOut() noexcept;
        void renderFadeOut (int numSamples, const Transport& transport) noexcept;
        void mixInto (juce::AudioBuffer<float>& output, int startSample, int numSamples) noexcept;

        int fadingEngine = -1;
        int fadeRemaining = 0, fadeLength = 441;
        juce::AudioBuffer<float> fadeScratch;
        juce::MidiBuffer noMidi;

        std::atomic<float>* enabledParam = nullptr;
        std::atomic<float>* engineParam = nullptr;
        std::atomic<float>* volumeParam = nullptr;
        std::atomic<float>* panParam = nullptr;
        std::atomic<float>* keyLowParam = nullptr;
        std::atomic<float>* keyHighParam = nullptr;

        juce::AudioBuffer<float> scratch;
        juce::MidiBuffer layerMidi;
        juce::SmoothedValue<float> gainLeft, gainRight;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Layer)
    };
}
