#pragma once

namespace CrazyDiamondMachine::Ems
{
    constexpr int numSources = 9;
    constexpr int numDestinations = 9;
    constexpr int maxSteps = 16;

    // Pin-matrix rows (sources) and columns (destinations). Order and keys are part of the
    // stable parameter IDs: APPEND only, never reorder or rename.
    enum Source { SrcOsc1, SrcOsc2, SrcOsc3, SrcNoise, SrcEnv, SrcJoyX, SrcJoyY, SrcRing, SrcSeq };
    enum Destination { DstFilterIn, DstOutput, DstOsc1Pitch, DstOsc2Pitch, DstOsc3Pitch, DstCutoff, DstResonance, DstLevel, DstReverb };

    inline constexpr const char* sourceKeys[numSources]  = { "osc1", "osc2", "osc3", "noise", "env", "joyX", "joyY", "ring", "seq" };
    inline constexpr const char* sourceNames[numSources] = { "Osc 1", "Osc 2", "Osc 3", "Noise", "Envelope", "Joy X", "Joy Y", "Ring Mod", "Sequencer" };
    inline constexpr const char* destKeys[numDestinations]  = { "filterIn", "output", "osc1Pitch", "osc2Pitch", "osc3Pitch", "cutoff", "resonance", "level", "reverb" };
    inline constexpr const char* destNames[numDestinations] = { "Filter In", "Output", "Osc 1 Pitch", "Osc 2 Pitch", "Osc 3 Pitch", "Cutoff", "Resonance", "Level", "Reverb" };

    enum class SeqRun { Free = 0, HostPlay = 1, KeyHeld = 2 };

    /**
        Plain snapshot of every EMS control. The engine fills it from the APVTS each block;
        tests fill it directly. These member defaults ARE the parameter defaults (the engine
        reads them when it builds the parameter layout).
    */
    struct Params
    {
        // Oscillator 1: sine + ramp outputs
        float osc1Tune = 0.0f, osc1Fine = 0.0f, osc1Sine = 1.0f, osc1Saw = 0.0f;
        // Oscillator 2: square + triangle outputs, shape = pulse width
        float osc2Tune = 0.0f, osc2Fine = 5.0f, osc2Square = 0.6f, osc2Tri = 0.0f, osc2Shape = 0.5f;
        // Oscillator 3: LFO-capable (free rate) or key-tracked
        float osc3KeyTrack = 0.0f, osc3Tune = -12.0f, osc3Rate = 4.0f, osc3Square = 0.0f, osc3Tri = 1.0f;

        float noiseColour = 0.0f;   // -1 dark .. +1 bright

        // Filter (18 dB diode)
        float cutoff = 1200.0f, resonance = 0.3f, filterKeyTrack = 0.5f;

        // Trapezoid envelope
        float envAttack = 0.01f, envOn = 0.1f, envDecay = 0.4f, envOff = 0.5f, envRepeat = 0.0f;
        float envVca = 1.0f;        // 1: envelope opens the output. 0: drone (always on)

        // Spring reverb
        float reverbMix = 0.2f, reverbDecay = 0.5f, reverbTone = 0.5f;

        // Joystick
        float joyX = 0.0f, joyY = 0.0f;
        float joyXcc = 0.0f, joyYcc = 0.0f; // MIDI CC number, 0 = off

        float drift = 0.3f;         // oscillator instability
        float level = 0.8f;

        // Sequencer
        float seqOn = 0.0f, seqRun = 0.0f, seqSteps = 8.0f, seqRate = 3.0f; // rate 3 = 1/16
        float seqGate = 0.5f, seqTranspose = 1.0f, seqFilterAmt = 1.5f;      // filter amount in octaves
        float stepOn[maxSteps] {}, stepPitch[maxSteps] {}, stepFilter[maxSteps] {};

        // Pin matrix amounts [source][destination], -1..1
        float pins[numSources][numDestinations] {};

        Params()
        {
            pins[SrcOsc1][DstFilterIn] = 0.6f;
            pins[SrcOsc2][DstFilterIn] = 0.4f;
            pins[SrcEnv][DstCutoff] = 0.35f;

            // An original eight-step pattern (semitones), with alternating filter accents.
            const float pattern[maxSteps] = { 0, 7, 12, 10, 3, 12, 5, 10, 0, 7, 12, 10, 3, 12, 5, 10 };
            for (int i = 0; i < maxSteps; ++i)
            {
                stepOn[i] = 1.0f;
                stepPitch[i] = pattern[i];
                stepFilter[i] = (i % 2 == 0) ? 0.7f : 0.25f;
            }
        }
    };
}
