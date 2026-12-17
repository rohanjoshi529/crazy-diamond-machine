#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/Transport.h"
#include "dsp/fx/FxUnits.h"
#include "DrumVoices.h"
#include "RhythmParams.h"
#include <array>

namespace CrazyDiamondMachine::Rhythm
{
    /**
        Rhythm Box: CR-78-style analog drum voices, played from MIDI notes and/or a
        16-step pattern player (Off / Host Sync / Free tempo, swing, length 1-16), with
        kit-wide gated-reverb and echo sends. Real-time safe.

        MIDI: 35/36 kick, 37 rim, 38/40 snare, 42/44/46 hi-hat, 54 tambourine,
        56 cowbell, 62/63/64 conga, 73/74 guiro.
    */
    class RhythmSynth
    {
    public:
        void prepare (double sampleRate, int maximumBlockSize);
        void reset();
        void setParams (const Params& newParams) noexcept { params = newParams; }
        void setTransport (const Transport& t) noexcept { transport = t; }

        /** Renders numSamples, ADDING into the buffer (stereo if it has 2+ channels). */
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples);

        static int voiceForNote (int note) noexcept;

        // Introspection for tests
        int getStepsFired() const noexcept { return stepsFired; }
        int getTriggerCount (int voice) const noexcept { return triggers[(size_t) voice]; }
        bool isRunning() const noexcept { return running; }

    private:
        void startBlock (int numSamples);
        void fireStep (long long step);
        double stepTime (long long step) const noexcept;
        void trigger (int voice, float velocity);

        Params params;
        Transport transport;
        double sampleRate = 44100.0;

        DrumKit kit;
        Fx::GatedReverb gated;
        Fx::MultiHeadEcho echo;

        // Pattern clock, in 16th-note steps
        bool running = false;
        PlayMode lastMode = PlayMode::Off;
        bool hostWasPlaying = false;
        double position = 0.0, increment = 0.0;
        long long nextStep = 0;

        int stepsFired = 0;
        std::array<int, numVoices> triggers {};
    };
}
