#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/analog/Modulators.h"
#include "dsp/tapes/TapesSynth.h" // SvfCoeffs / SvfState
#include "ComboParams.h"
#include "EnsembleChorus.h"
#include <array>

namespace CrazyDiamondMachine::Combo
{
    /**
        Combo Keys: 60s home organ (LOWREY), string ensemble (SOLINA) and drawbar organ (COMBO).

        LOWREY and SOLINA use a divide-down tone bank like the originals: 12 top-octave
        master oscillators, every key's phase derived from its master by octave division,
        so all octaves are phase-locked and the vibrato (on the masters) moves every key
        together. COMBO is a 9-drawbar sine organ with percussion and key click.
        Fully polyphonic (every held key sounds) up to maxVoices. Real-time safe.
    */
    class ComboSynth
    {
    public:
        static constexpr int maxVoices = 48;
        static constexpr int bassSplitNote = 48; // SOLINA bass section: keys below C3

        ComboSynth();

        void prepare (double sampleRate, int maximumBlockSize);
        void reset();
        void setParams (const Params& newParams) noexcept { params = newParams; }

        /** Renders numSamples, ADDING into the buffer (stereo if it has 2+ channels). */
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples);

        int getNumActiveVoices() const noexcept;

    private:
        struct Voice
        {
            int note = -1;
            bool active = false, held = false;
            std::uint32_t age = 0;
            double time = 0.0;          // seconds since note-on
            float gate = 0.0f;          // attack/release envelope 0..1
            float perc = 0.0f;          // COMBO percussion envelope
            float click = 0.0f;         // COMBO key-click envelope
            float guitarLp = 0.0f;      // LOWREY guitar pluck filter state
            std::array<float, 5> decays {}; // LOWREY percussive-stop envelopes (+ guitar tone)
            std::array<double, Combo::numDrawbars> phases {}; // COMBO

            // Voice stealing: the old note fades out over a few ms, then the pending note starts.
            int stealFade = 0;
            int pendingNote = -1;
            float pendingPerc = 0.0f;

            // Pitch-dependent values, refreshed at control rate (vibrato and bend) and at note-on.
            int pitchClass = 0;
            std::array<double, 4> lwFactor {}, lwInc {};      // LOWREY footages 8' 4' 2' 1'
            std::array<float, 4> lwFade {};
            std::array<double, Combo::numDrawbars> incs {};  // COMBO tonewheels
            std::array<float, Combo::numDrawbars> gains {};
        };

        void handleMidi (const juce::uint8* data, int numBytes);
        void noteOn (int note);
        void startVoice (Voice& v, int note, float perc);
        void updateVoicePitch (Voice& v) noexcept;
        void noteOff (int note);
        void renderRange (juce::AudioBuffer<float>& buffer, int start, int end);
        void updateControl (int numSamples);

        float renderLowrey (Voice& v) noexcept;
        void renderSolina (Voice& v, std::array<float, 4>& sections) noexcept;
        float renderCombo (Voice& v) noexcept;

        /** Divide-down phase [0,1) and per-sample increment of a key at a given footage multiplier. */
        void keyPhase (int note, double multiplier, double& phase, double& inc) const noexcept;

        Params params;
        double sampleRate = 44100.0;
        std::array<Voice, maxVoices> voices;
        std::uint32_t voiceCounter = 0;
        int stealFadeSamples = 144;
        Analog::Rng rng { 0xC0B0u };

        // Divide-down tone bank: master cycles count up and wrap at a power of two that
        // every octave division divides, so derived key phases never jump.
        static constexpr double masterWrap = 4096.0;
        std::array<double, 12> masterCycles {};
        std::array<double, 12> masterBaseInc {};
        double pitchFactor = 1.0;   // vibrato and pitch bend, applied to the masters
        double vibratoPhase = 0.0;
        float bend = 0.0f;          // semitones

        // Per-block derived values
        Model model = Model::Lowrey;
        float attackStep = 1.0f, releaseMul = 0.0f;
        std::array<float, 5> decayMul {};
        std::array<float, Combo::numDrawbars> drawbarAmps {};
        float percMul = 0.0f, clickMul = 0.0f;
        int controlCounter = 0;

        // Output shaping
        float toneLp = 0.0f, toneCoeff = 0.1f;
        std::array<Tapes::SvfCoeffs, 4> sectionCoeffs;
        std::array<Tapes::SvfState, 4> sectionFilters;
        EnsembleChorus ensemble;
        float clickLp = 0.0f;
    };
}
