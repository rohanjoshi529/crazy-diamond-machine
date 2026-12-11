#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "AnalogParams.h"
#include "BlepOscillator.h"
#include "Envelope.h"
#include "LadderFilter.h"
#include "Modulators.h"
#include <array>

namespace CrazyDiamondMachine::Analog
{
    /**
        The virtual-analog synth core behind the "Analog" engine. Independent of the plugin
        (no APVTS), so it can be unit tested. render() is real-time safe: all voices are
        preallocated and nothing allocates, locks or does I/O.
    */
    class AnalogSynth
    {
    public:
        static constexpr int maxVoices = 10;

        AnalogSynth();

        void prepare (double sampleRate, int maximumBlockSize);
        void reset();

        void setParams (const Params& newParams) noexcept { params = newParams; }
        const Params& getParams() const noexcept { return params; }

        /** Adds numSamples of output into every channel of buffer, starting at sample 0. */
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples);

        int getNumActiveVoices() const noexcept;

    private:
        struct Voice
        {
            std::array<BlepOscillator, 3> osc;
            LadderFilter filter;
            Envelope ampEnv, filterEnv;
            std::array<SlowDrift, 4> drift; // osc 1..3 pitch, cutoff (Age)
            SlowDrift slopDrift;
            Rng rng;

            int note = -1;
            bool held = false;
            float velocity = 0.0f;
            std::uint32_t age = 0;
            double pitch = 60.0, targetPitch = 60.0;
            float unisonOffset = 0.0f; // semitones
            float slopDetune = 0.0f;   // cents
            float envTimeScale = 1.0f;
            int startDelay = 0;        // samples (slop timing drift)

            // Control-rate state
            std::array<double, 3> inc {};
            float baseG = 0.1f;
            float pulseWidth = 0.5f;
            float ampGain = 1.0f;

            bool isActive() const noexcept { return ampEnv.isActive() || startDelay > 0; }
        };

        void handleMidi (const juce::uint8* data, int numBytes);
        void noteOn (int note, float velocity);
        void noteOff (int note);
        void allNotesOff();
        void silenceAll();

        bool isMonoMode() const noexcept;
        int getPolyVoiceCount() const noexcept;
        void startVoice (Voice& v, int note, float velocity, bool retrigger);

        void renderRange (juce::AudioBuffer<float>& buffer, int start, int end);
        void updateGlobals (int numSamples);
        void updateVoiceControl (Voice& v, int numSamples);
        void renderVoice (Voice& v, juce::AudioBuffer<float>& buffer, int start, int numSamples);

        Params params;
        double sampleRate = 44100.0;
        std::array<Voice, maxVoices> voices;

        // Mono note stack (last-note priority)
        std::array<int, 32> noteStack {};
        int stackSize = 0;

        int currentModel = -1;
        bool currentUnison = false;
        std::uint32_t voiceCounter = 0;
        Rng rng { 0xC0FFEEu };

        // Performance controllers
        float modWheel = 0.0f, aftertouch = 0.0f, pitchBend = 0.0f;

        // Global modulation, refreshed every control step
        Lfo lfo1, lfo2;
        float globalPitch = 0.0f;     // semitones
        float globalCutoff = 0.0f;    // octaves
        float ampMod = 1.0f;
        float pwMod = 0.0f;
        float voiceGain = 0.5f;
    };
}
