#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/Transport.h"
#include "dsp/analog/BlepOscillator.h"
#include "dsp/analog/Modulators.h"
#include "DiodeFilter.h"
#include "EmsParams.h"
#include "SpringReverb.h"
#include "StepSequencer.h"
#include "TrapezoidEnvelope.h"
#include <array>

namespace CrazyDiamondMachine::Ems
{
    /**
        Monophonic VCS3 / Synthi AKS emulation: three oscillators, noise, ring modulator,
        18 dB diode filter, trapezoid envelope, spring reverb, a pin matrix routing any
        source to any destination, a joystick, and a host-syncable step sequencer that can
        play the engine on its own. No APVTS dependency, so it can be unit tested.
        render() is real-time safe.
    */
    class EmsSynth
    {
    public:
        EmsSynth();

        void prepare (double sampleRate, int maximumBlockSize);
        void reset();

        void setParams (const Params& newParams) noexcept { params = newParams; }
        void setTransport (const Transport& t) noexcept { transport = t; }

        /** Adds numSamples of output into buffer (stereo reverb: ch 0 / ch 1), from sample 0. */
        void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples);

        // Introspection for tests and UI.
        bool isSequencerRunning() const noexcept { return seqRunning; }
        int getCurrentStep() const noexcept { return currentStep; }
        int getStepTriggerCount() const noexcept { return stepTriggers; }
        float getJoystickX() const noexcept { return joyX; }
        float getJoystickY() const noexcept { return joyY; }

    private:
        void handleMidi (const juce::uint8* data, int numBytes);
        void updateControl();
        void updateSequencerState (int numSamples);
        void renderSample (float& outLeft, float& outRight);

        Params params;
        Transport transport;
        double sampleRate = 44100.0;

        // Oscillators (paired BLEP oscillators share increments so they stay phase-locked)
        Analog::BlepOscillator osc1Saw, osc2Square, osc2Tri, osc3Square, osc3Tri;
        DiodeFilter filter;
        TrapezoidEnvelope envelope;
        SpringReverb reverb;
        StepSequencer sequencer;
        Analog::Rng rng { 0xE5E5E5u };
        std::array<Analog::SlowDrift, 3> drift;

        // Keyboard
        std::array<int, 32> noteStack {};
        int stackSize = 0;
        int lastKey = 60;
        float pitchBend = 0.0f;

        // Joystick (parameter value, overridden by mapped MIDI CCs until the parameter moves)
        float joyTargetX = 0.0f, joyTargetY = 0.0f, joyX = 0.0f, joyY = 0.0f;
        float lastParamX = 0.0f, lastParamY = 0.0f;
        bool joyInitialised = false;

        // Sequencer state
        bool seqRunning = false, seqGateOpen = false;
        int currentStep = 0, stepTriggers = 0;
        double seqIncrement = 0.0;
        float seqCv = 0.0f;

        // Control-rate values
        int controlCounter = 0;
        double basePitch = 60.0;
        std::array<float, 3> driftSemis {};
        float noiseLp = 0.0f, noiseLpCoeff = 0.1f;

        // Previous-sample matrix outputs (pitch destinations use these: VCS3 feedback patches)
        std::array<float, numDestinations> dest {};

        // Active pins, rebuilt at control rate so silent pins cost nothing
        struct Pin { int src, dst; float amount; };
        std::array<Pin, numSources * numDestinations> activePins {};
        int numActivePins = 0;
    };
}
