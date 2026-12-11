#pragma once

namespace CrazyDiamondMachine::Analog
{
    enum class Model { Mini = 0, Arp = 1, Prophet = 2 };

    /**
        Plain snapshot of every Analog engine control. The engine copies the APVTS values
        into this once per block; tests fill it directly. Defaults here must match the
        defaults in AnalogEngine's parameter table.

        Choice, bool and int controls are stored as floats (index, 0/1, integer value).
    */
    struct Params
    {
        float model = 0.0f;            // Model: MINI / ARP / PROPHET

        // Oscillators (PROPHET uses osc 1 = A, osc 2 = B; osc 3 is MINI/ARP only)
        float osc1Wave = 0.0f;         // Wave: Saw / Pulse / Triangle
        float osc2Wave = 0.0f;
        float osc3Wave = 2.0f;
        float osc2Semi = 0.0f;         // -24..24
        float osc2Fine = 7.0f;         // cents
        float osc3Semi = -12.0f;
        float osc3Fine = -4.0f;
        float osc1Level = 1.0f;
        float osc2Level = 0.7f;
        float osc3Level = 0.0f;
        float noiseLevel = 0.0f;
        float pulseWidth = 0.5f;
        float pwmAmount = 0.0f;        // LFO 1 -> pulse width
        float sync = 0.0f;             // ARP: osc 2 synced to osc 1. PROPHET: osc A synced to osc B.

        // Filter
        float cutoff = 1800.0f;        // Hz
        float resonance = 0.25f;       // 0..1, self-oscillates near 1
        float drive = 0.2f;
        float filterEnvAmount = 0.45f; // -1..1 (x 7 octaves)
        float keyTrack = 0.5f;

        // Envelopes (seconds / level)
        float fAttack = 0.005f, fDecay = 0.5f, fSustain = 0.3f, fRelease = 0.5f;
        float aAttack = 0.005f, aDecay = 0.3f, aSustain = 0.8f, aRelease = 0.3f;
        float miniDecayRelease = 1.0f; // MINI: release follows decay time (the Minimoog "decay" switch)

        // Mono behaviour (MINI, ARP, PROPHET unison)
        float glide = 0.0f;            // seconds
        float legato = 1.0f;           // single-trigger: no envelope retrigger while a key is held

        float arpSoloist = 0.0f;       // ARP "Pro Soloist": aftertouch -> vibrato + brightness

        // PROPHET
        float voices = 5.0f;           // 5..10
        float unison = 0.0f;
        float unisonDetune = 0.3f;
        float pmFilterEnv = 0.0f;      // poly-mod source amounts
        float pmOscB = 0.0f;
        float pmToFreq = 1.0f;         // poly-mod destinations
        float pmToPW = 0.0f;
        float pmToFilter = 0.0f;
        float slop = 0.3f;             // per-voice detune and timing drift

        // LFOs
        float lfo1Rate = 5.0f, lfo1Shape = 0.0f, lfo1Pitch = 0.4f, lfo1Cutoff = 0.0f;
        float lfo2Rate = 0.5f, lfo2Shape = 1.0f, lfo2Pitch = 0.0f, lfo2Cutoff = 0.0f, lfo2Amp = 0.0f;

        // Performance routing
        float wheelLfo = 1.0f;         // how much the mod wheel gates LFO 1 depth
        float wheelCutoff = 0.0f;      // octaves
        float atVibrato = 0.0f;        // semitones
        float atCutoff = 0.0f;         // octaves
        float velAmp = 0.5f;
        float velCutoff = 0.5f;        // octaves
        float bendRange = 2.0f;        // 2..12 semitones

        float age = 0.2f;              // global analog drift
        float level = 0.8f;
    };
}
