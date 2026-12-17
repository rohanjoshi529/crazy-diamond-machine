#pragma once

#include "Engine.h"
#include <array>

namespace CrazyDiamondMachine
{
    /** Test engine: a simple polyphonic sine wave with an ADSR envelope. Lock- and allocation-free. */
    class SineEngine final : public Engine
    {
    public:
        SineEngine();

        juce::String getName() const override { return "Sine Test"; }
        void prepare (double sampleRate, int maximumBlockSize) override;
        void reset() override;
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples) override;

    private:
        struct Voice
        {
            int note = -1;
            bool held = false;
            double phase = 0.0;
            double phaseDelta = 0.0;
            float level = 0.0f;
            juce::uint32 age = 0;
            juce::ADSR envelope;

            // Voice stealing: the old note fades out over a few ms, then the pending note starts.
            int stealFade = 0;
            int pendingNote = -1;
            float pendingVelocity = 0.0f;

            bool isActive() const noexcept { return envelope.isActive() || stealFade > 0; }
        };

        void handleMidiEvent (const juce::uint8* data, int numBytes);
        void noteOn (int note, float velocity);
        void startVoice (Voice&, int note, float velocity);
        void noteOff (int note);
        void renderVoices (juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

        static constexpr int numVoices = 16;
        std::array<Voice, numVoices> voices;
        double sampleRate = 44100.0;
        juce::uint32 voiceCounter = 0;
        int stealFadeSamples = 144;
    };
}
