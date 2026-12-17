#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/analog/BlepOscillator.h"
#include "dsp/analog/Modulators.h"
#include "SampleSet.h"
#include "TapesParams.h"
#include <array>

namespace CrazyDiamondMachine::Tapes
{
    /** Zero-delay state-variable filter coefficients (Simper/Cytomic): stable at any setting. */
    struct SvfCoeffs
    {
        float a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;

        static SvfCoeffs make (float hz, float q, double sampleRate) noexcept;
    };

    struct SvfState
    {
        float ic1 = 0.0f, ic2 = 0.0f;

        /** Returns the band-pass output; lowpass receives the low-pass output. */
        float process (const SvfCoeffs& c, float x, float& lowpass) noexcept
        {
            const float v3 = x - ic2;
            const float v1 = c.a1 * ic1 + c.a2 * v3;
            const float v2 = ic2 + c.a2 * ic1 + c.a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            lowpass = v2;
            return v1;
        }

        void reset() noexcept { ic1 = ic2 = 0.0f; }
    };

    /**
        Mellotron-style "tape" instrument. Each key is its own tape: 8 seconds long with a
        natural fade, soft attack, per-key wow/flutter, per-key tuning and level variation
        (Tape Condition), a Speed control, tape saturation and hiss. The sound comes from
        synthesis, or from a loaded per-key sample set. Real-time safe.
    */
    class TapesSynth
    {
    public:
        static constexpr int maxVoices = 35; // one per key on an M400
        static constexpr double tapeSeconds = 8.0;

        TapesSynth();

        void prepare (double sampleRate, int maximumBlockSize);
        void reset();

        void setParams (const Params& newParams) noexcept { params = newParams; }

        /** The sample set to use for this block (nullptr = none). Must stay valid for the block. */
        void setSampleSet (const SampleSet* set) noexcept { sampleSet = set; }

        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples);

        int getNumActiveVoices() const noexcept;

        /** Deterministic per-key value in [-1, 1] (the "condition" of that key's tape). */
        static float keyHash (int note, int salt) noexcept;

    private:
        struct Voice
        {
            std::array<Analog::BlepOscillator, 3> saw, pulse;
            std::array<float, 3> detune {};      // semitone offsets per ensemble player
            std::array<SvfState, 3> formant;
            SvfState lowpass;
            SvfCoeffs lowpassCoeffs;
            Analog::Rng rng;
            Analog::SlowDrift flutterJitter;

            int note = -1;
            bool active = false, held = false;
            float velocityGain = 1.0f;
            std::uint32_t age = 0;

            double tapeTime = 0.0;   // seconds of tape played (runs faster at higher Speed)
            double noteTime = 0.0;   // real seconds since note-on
            float attackPhase = 0.0f;
            float releaseGain = 1.0f;

            float wowPhase = 0.0f, wowRate = 1.0f, flutterPhase = 0.0f, flutterRate = 8.0f, vibratoPhase = 0.0f;
            float tuneCents = 0.0f, levelGain = 1.0f, wobble = 1.0f;
            float hissLp = 0.0f;
            float tapeDecayGain = 1.0f; // recording decay over the tape, at control rate

            double samplePosition = 0.0;
            std::array<double, 3> inc {};
            double sampleInc = 1.0;
        };

        void handleMidi (const juce::uint8* data, int numBytes);
        void noteOn (int note, float velocity);
        void noteOff (int note);
        void updateVoiceControl (Voice& v, int numSamples, bool useSamples);
        float renderVoiceSample (Voice& v, bool useSamples, float& hissOut);
        void renderRange (juce::AudioBuffer<float>& buffer, int start, int end);

        Params params;
        const SampleSet* sampleSet = nullptr;
        double sampleRate = 44100.0;
        std::array<Voice, maxVoices> voices;
        std::uint32_t voiceCounter = 0;

        int presetIndex = -1;
        double coeffSampleRate = 0.0;
        std::array<SvfCoeffs, 3> formantCoeffs;

        int controlCounter = 0;
        float toneLp = 0.0f, toneCoeff = 0.1f, hissCoeff = 0.1f;
        double blockSpeedRatio = 1.0;  // tape Speed as a rate ratio, set per render block
        float blockReleaseMul = 1.0f;   // per-sample release multiplier, set per render block
    };
}
