#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/Transport.h"

namespace juce { class AudioProcessorValueTreeState; }

namespace CrazyDiamondMachine
{
    /**
        Common interface for every sound engine.

        Engines are created up front (never on the audio thread) and owned by a Layer.
        prepare() is called from prepareToPlay; reset() and render() are called on the
        audio thread and must be real-time safe: no allocation, no locks, no file I/O.
    */
    class Engine
    {
    public:
        virtual ~Engine() = default;

        /** Human-readable name shown in the engine selector. */
        virtual juce::String getName() const = 0;

        /**
            Caches pointers to this engine's own parameters (registered through
            EngineRegistry::addParameters). Called once on the message thread.
        */
        virtual void attachToParameters (juce::AudioProcessorValueTreeState&, int /*layerIndex*/) {}

        /** Called on the message thread after the plugin state has been replaced (e.g. a project loaded). */
        virtual void onStateRestored() {}

        /** Called before playback starts. Allocation is allowed here. */
        virtual void prepare (double sampleRate, int maximumBlockSize) = 0;

        /** Silence all voices immediately (e.g. when the engine is swapped out). Real-time safe. */
        virtual void reset() = 0;

        /** Host tempo/position for the next render() call (ppq already offset to its sample 0). */
        virtual void setTransport (const Transport&) {}

        /**
            Renders numSamples samples, ADDING into buffer channels starting at sample 0.
            MIDI timestamps in midi are relative to sample 0 of this call. Real-time safe.
        */
        virtual void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples) = 0;
    };
}
