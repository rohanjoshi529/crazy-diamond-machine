#pragma once

#include <array>

namespace CrazyDiamondMachine::Tapes
{
    /** Tape voices. The index is stored in a parameter: APPEND only, never reorder. */
    inline constexpr const char* voiceNames = "3 Violins|Cello|Flute|MkII Flute|Male Choir|Female Choir|8 Choir|Brass|MkII Strings+Brass";
    constexpr int numVoices = 9;

    enum class Source { Synthesis = 0, Samples = 1 };

    /**
        Plain snapshot of every Tapes control. These member defaults ARE the parameter
        defaults (the engine reads them when it builds the parameter layout).
    */
    struct Params
    {
        float voice = 0.0f;
        float source = 0.0f;       // Synthesis / Samples
        float velocity = 0.0f;     // off by default, like the real instrument
        float attack = 0.0f;       // extra attack time (seconds) on top of the voice's own
        float release = 0.25f;     // seconds (tape lifting off the head)
        float tapeLimit = 1.0f;    // 8-second tape length with natural fade
        float wow = 0.3f;
        float flutter = 0.3f;
        float saturation = 0.3f;
        float hiss = 0.15f;
        float condition = 0.3f;    // per-key tuning / level / wobble variation
        float speed = 0.0f;        // -1..1 = -2..+2 semitones (and shorter/longer tape)
        float tone = 0.0f;         // -1 dark .. +1 bright
        float level = 0.8f;
    };

    struct Formant { float freq, q, gain; };

    /** How a tape voice is synthesised. */
    struct VoicePreset
    {
        float saw, pulse, tri, pulseWidth;
        int ensemble;              // detuned oscillators per key (players on the tape)
        float detuneCents;
        float vibratoRate, vibratoCents, vibratoDelay;
        float breath;              // breath / bow noise
        float attack;              // seconds
        float lowpassHz, lowpassKeyTrack;
        float blatOctaves, blatTime; // brass-style filter opening at note start
        std::array<Formant, 3> formants;
        float formantMix;          // 0 = dry source, 1 = formants only
        float wowBoost, flutterBoost;
        float decaySeconds;        // slow natural decay of the recording
        float gain;
    };

    inline const VoicePreset& getPreset (int index) noexcept
    {
        static const VoicePreset presets[numVoices] = {
            // 3 Violins: three slightly detuned players, delayed vibrato, body resonances
            { 1.0f, 0.0f, 0.0f, 0.5f, 3, 9.0f,  5.6f, 12.0f, 0.25f, 0.02f, 0.12f, 5200.0f, 0.3f, 0.0f, 0.1f,
              {{ { 450.0f, 2.0f, 0.6f }, { 1200.0f, 2.0f, 0.4f }, { 2800.0f, 3.0f, 0.4f } }}, 0.5f, 1.0f, 1.0f, 14.0f, 0.9f },
            // Cello
            { 1.0f, 0.0f, 0.0f, 0.5f, 1, 0.0f,  5.0f, 10.0f, 0.2f, 0.03f, 0.09f, 2600.0f, 0.3f, 0.0f, 0.1f,
              {{ { 250.0f, 2.0f, 0.7f }, { 700.0f, 2.0f, 0.5f }, { 1600.0f, 3.0f, 0.3f } }}, 0.5f, 1.0f, 1.0f, 12.0f, 1.0f },
            // Flute
            { 0.1f, 0.0f, 1.0f, 0.5f, 1, 0.0f,  5.0f, 8.0f, 0.3f, 0.15f, 0.08f, 3600.0f, 0.4f, 0.0f, 0.1f,
              {{ { 1000.0f, 1.0f, 0.0f }, { 2000.0f, 1.0f, 0.0f }, { 3000.0f, 1.0f, 0.0f } }}, 0.0f, 1.0f, 1.0f, 16.0f, 1.0f },
            // MkII Flute: breathier and more wobbly
            { 0.05f, 0.0f, 1.0f, 0.5f, 1, 0.0f, 4.5f, 14.0f, 0.15f, 0.3f, 0.1f, 2800.0f, 0.4f, 0.0f, 0.1f,
              {{ { 1000.0f, 1.0f, 0.0f }, { 2000.0f, 1.0f, 0.0f }, { 3000.0f, 1.0f, 0.0f } }}, 0.0f, 2.0f, 2.5f, 12.0f, 1.0f },
            // Male Choir ("ah")
            { 0.8f, 0.3f, 0.0f, 0.3f, 3, 12.0f, 5.0f, 10.0f, 0.3f, 0.05f, 0.2f, 4000.0f, 0.2f, 0.0f, 0.1f,
              {{ { 700.0f, 6.0f, 1.0f }, { 1150.0f, 7.0f, 0.7f }, { 2500.0f, 8.0f, 0.4f } }}, 0.9f, 1.0f, 1.0f, 14.0f, 1.6f },
            // Female Choir (formant-filtered "ah")
            { 0.8f, 0.3f, 0.0f, 0.3f, 3, 12.0f, 5.5f, 12.0f, 0.3f, 0.05f, 0.22f, 5000.0f, 0.2f, 0.0f, 0.1f,
              {{ { 850.0f, 6.0f, 1.0f }, { 1250.0f, 7.0f, 0.6f }, { 2900.0f, 9.0f, 0.4f } }}, 0.9f, 1.0f, 1.0f, 14.0f, 1.6f },
            // 8 Choir: mixed voices, wider ensemble
            { 0.8f, 0.3f, 0.0f, 0.35f, 3, 15.0f, 5.2f, 11.0f, 0.3f, 0.06f, 0.25f, 4500.0f, 0.2f, 0.0f, 0.1f,
              {{ { 780.0f, 5.0f, 1.0f }, { 1200.0f, 6.0f, 0.7f }, { 2700.0f, 8.0f, 0.4f } }}, 0.85f, 1.0f, 1.0f, 14.0f, 1.6f },
            // Brass: filter "blat" at the start of each note
            { 1.0f, 0.0f, 0.0f, 0.5f, 2, 5.0f,  5.0f, 3.0f, 0.4f, 0.01f, 0.06f, 1800.0f, 0.5f, 2.0f, 0.25f,
              {{ { 1100.0f, 2.0f, 0.5f }, { 2200.0f, 2.0f, 0.2f }, { 3500.0f, 2.0f, 0.1f } }}, 0.3f, 1.0f, 1.0f, 10.0f, 0.9f },
            // MkII Strings + Brass combo
            { 1.0f, 0.0f, 0.0f, 0.5f, 3, 10.0f, 5.0f, 8.0f, 0.3f, 0.02f, 0.1f, 3500.0f, 0.35f, 1.0f, 0.2f,
              {{ { 450.0f, 2.0f, 0.5f }, { 1100.0f, 2.0f, 0.5f }, { 2800.0f, 3.0f, 0.3f } }}, 0.4f, 1.3f, 1.3f, 12.0f, 0.9f },
        };

        return presets[index < 0 ? 0 : (index >= numVoices ? numVoices - 1 : index)];
    }
}
