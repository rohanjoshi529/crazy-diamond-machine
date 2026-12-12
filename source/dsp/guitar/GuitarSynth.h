#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/Transport.h"
#include "GuitarFx.h"
#include "GuitarParams.h"
#include "KarplusString.h"
#include <array>

namespace CrazyDiamondMachine::Guitar
{
    /**
        Keyboard-played electric lead guitar: one Karplus-Strong string through single-coil
        pickups, then compressor -> overdrive/fuzz -> clean-loud valve amp -> 4x12 cabinet
        filter -> tape echo -> reverb.

        Monophonic like a lead line: overlapping notes slide (legato), detached notes pick.
        Pitch bend (2-12 semitones) for bends; mod wheel / aftertouch add upward finger
        vibrato; a held note "blooms" into amp feedback after Bloom Time. Real-time safe.
    */
    class GuitarSynth
    {
    public:
        GuitarSynth();

        void prepare (double sampleRate, int maximumBlockSize);
        void reset();
        void setParams (const Params& newParams) noexcept { params = newParams; }
        void setTransport (const Transport& t) noexcept { transport = t; }

        /** Renders numSamples, ADDING into the buffer (stereo if it has 2+ channels). */
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples);

        // Introspection for tests
        int getPluckCount() const noexcept { return pluckCount; }
        double getCurrentPitch() const noexcept { return currentPitch + bendSmoothed * bendSemitones(); }
        double getVibratoSemitones() const noexcept { return lastVibrato; }
        bool isNoteHeld() const noexcept { return stackSize > 0; }

        /** Fraction of the string from the bridge for one Strat pickup. */
        static float pickupPosition (int pickupIndex) noexcept;

    private:
        void handleMidi (const juce::uint8* data, int numBytes);
        void noteOn (int note, float velocity);
        void noteOff (int note);
        void updateControl();
        void renderRange (juce::AudioBuffer<float>& buffer, int start, int end);
        double bendSemitones() const noexcept;

        Params params;
        Transport transport;
        double sampleRate = 44100.0;
        Analog::Rng rng { 0x6117A2u };
        Analog::SlowDrift vibratoDrift;

        KarplusString string;
        Biquad pickupResonance, bodyLow, bodyHigh, feedbackBand;
        DcBlocker dcBlock;
        Compressor compressor;
        Drive drive;
        TubeAmp amp;
        Cabinet cabinet;
        TapeEcho echo;
        FdnReverb reverb;

        // Mono note stack (most recent last)
        std::array<int, 16> stack {};
        int stackSize = 0;

        double currentPitch = 60.0, targetPitch = 60.0;
        double glideCoeff = 1.0;
        float bend = 0.0f, bendSmoothed = 0.0f, bendCoeff = 0.01f;
        float wheel = 0.0f, aftertouch = 0.0f;
        double vibratoPhase = 0.0, lastVibrato = 0.0;

        bool held = false;
        double holdSeconds = 0.0;
        float lastAmpOut = 0.0f, lastString = 0.0f;
        float lastVelocity = 0.8f;
        int pluckCount = 0;
        int controlCounter = 0;
    };
}
