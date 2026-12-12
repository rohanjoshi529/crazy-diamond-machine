#pragma once

namespace CrazyDiamondMachine::Guitar
{
    /** Choices stored in parameters: APPEND only, never reorder. */
    inline constexpr const char* pickupNames = "Bridge|Middle|Neck|Bridge+Middle|Neck+Middle";
    inline constexpr const char* bloomHarmonicNames = "Fundamental|Octave|Octave+Fifth";
    inline constexpr const char* pickModeNames = "Legato|Always Pick";
    inline constexpr const char* driveTypeNames = "Overdrive|Fuzz";
    inline constexpr const char* echoSyncNames = "Free|1/4|1/8 Dotted|1/8|1/4 Dotted|1/2";

    enum class Pickup { Bridge = 0, Middle = 1, Neck = 2, BridgeMiddle = 3, NeckMiddle = 4 };
    enum class PickMode { Legato = 0, AlwaysPick = 1 };

    /**
        Plain snapshot of every Guitar control. These member defaults ARE the parameter
        defaults, and they are the "Shine On" preset, so a fresh instance starts there.
    */
    struct Params
    {
        // String and pickups
        float pickup = (float) Pickup::Neck;
        float pickPosition = 0.2f;     // fraction of the string from the bridge
        float pickBrightness = 0.45f;
        float sustain = 9.0f;          // seconds (T60 of the low partials)
        float damping = 0.3f;
        float body = 0.15f;

        // Feedback bloom
        float bloom = 0.5f;
        float bloomTime = 2.0f;        // seconds of holding before the note blooms
        float bloomHarmonic = 1.0f;    // Octave

        // Expression
        float pickMode = (float) PickMode::Legato;
        float glide = 0.07f;           // seconds (slides)
        float bendRange = 2.0f;        // semitones
        float vibratoRate = 5.2f;      // Hz
        float vibratoDepth = 45.0f;    // cents, upward like finger vibrato
        float wheelVibrato = 1.0f;
        float aftertouchVibrato = 1.0f;

        // Chain
        float compressor = 0.65f;
        float driveType = 0.0f;
        float drive = 0.22f;
        float driveTone = 0.1f;
        float ampGain = 0.45f;
        float bass = 0.1f;
        float middle = 0.25f;
        float treble = 0.05f;
        float presence = 0.35f;
        float master = 0.55f;
        float cabinet = 1.0f;

        // Tape echo and reverb
        float echoSync = 0.0f;
        float echoTime = 0.46f;        // seconds (Free)
        float echoFeedback = 0.42f;
        float echoMix = 0.35f;
        float echoWow = 0.3f;
        float echoTone = -0.2f;
        float reverbMix = 0.35f;
        float reverbSize = 0.8f;

        float level = 0.7f;
    };

    /** Factory sub-presets (applied by the UI; they set the parameters above). */
    enum class Preset { ShineOn = 0, WishYouWereHere = 1 };

    inline Params makePreset (Preset preset) noexcept
    {
        Params p; // Shine On: compressed neck pickup, light drive, long echo and big reverb

        if (preset == Preset::WishYouWereHere)
        {
            // Cleaner and drier: bridge+middle "quack", less compression and drive,
            // a short slap of echo, a small room.
            p.pickup = (float) Pickup::BridgeMiddle;
            p.pickPosition = 0.15f;
            p.pickBrightness = 0.6f;
            p.sustain = 5.0f;
            p.damping = 0.2f;
            p.bloom = 0.1f;
            p.bloomTime = 3.0f;
            p.bloomHarmonic = 0.0f;
            p.glide = 0.05f;
            p.vibratoDepth = 30.0f;
            p.vibratoRate = 5.6f;
            p.compressor = 0.3f;
            p.drive = 0.05f;
            p.ampGain = 0.3f;
            p.middle = 0.1f;
            p.treble = 0.2f;
            p.presence = 0.45f;
            p.master = 0.4f;
            p.echoTime = 0.32f;
            p.echoFeedback = 0.2f;
            p.echoMix = 0.15f;
            p.reverbMix = 0.18f;
            p.reverbSize = 0.4f;
        }

        return p;
    }
}
