#pragma once

#include "DrumVoices.h"
#include <array>

namespace CrazyDiamondMachine::Rhythm
{
    constexpr int numSteps = 16;

    /** Stored in parameters: APPEND only, never reorder. */
    inline constexpr const char* patternNames = "User|Mama-Style Gated|Rock|Bossa|Slow Ballad";
    inline constexpr const char* playModeNames = "Off|Host Sync|Free";
    inline constexpr const char* echoSyncNames = "1/16|1/8|1/8 Dotted|1/4";

    enum class PlayMode { Off = 0, HostSync = 1, Free = 2 };
    enum PatternIndex { UserPattern = 0, MamaPattern = 1 };

    /**
        Preset patterns, one string per voice, 16th-note steps:
        '.' = rest, 'x' = hit, 'X' = accented hit. These are original patterns.
    */
    struct PresetPattern
    {
        std::array<const char*, numVoices> rows;
    };

    inline const PresetPattern& getPresetPattern (int index) noexcept
    {
        static const PresetPattern presets[] = {
            // 0: User (placeholder; the user pattern lives in parameters)
            {{ "................", "................", "................", "................",
               "................", "................", "................", "................" }},
            // 1: Mama-style: a dark, insistent machine groove built for heavy gated reverb and echo
            {{ "X.....x...x.....",   // kick
               "....X.......X...",   // snare
               "..........x....x",   // rim
               "x.x.X.x.x.x.X.x.",   // hi-hat
               "................",   // cowbell
               ".......x.....x..",   // conga
               "....x.......x...",   // tambourine
               "................" }},// guiro
            // 2: Rock
            {{ "X.....x.X.x.....", "....X.......X...", "................", "X.x.X.x.X.x.X.x.",
               "................", "................", "................", "................" }},
            // 3: Bossa
            {{ "X..x.x..X..x.x..", "................", "x..x..x...x..x..", "xxxxxxxxxxxxxxxx",
               "................", "......x.......x.", "................", "................" }},
            // 4: Slow ballad
            {{ "X.........x.....", "........X.......", "................", "x.x.x.x.x.x.x.x.",
               "................", "..............x.", "........x.......", "X..............." }},
        };

        constexpr int count = (int) (sizeof (presets) / sizeof (presets[0]));
        return presets[index < 0 ? 0 : (index >= count ? count - 1 : index)];
    }

    /** Velocity of one preset step (0 = rest). */
    inline float presetStepVelocity (int pattern, int voice, int step) noexcept
    {
        const char c = getPresetPattern (pattern).rows[(size_t) voice][step];
        return c == 'X' ? 1.0f : (c == 'x' ? 0.7f : 0.0f);
    }

    /**
        Plain snapshot of every Rhythm Box control. Member defaults ARE the parameter
        defaults.
    */
    struct Params
    {
        std::array<float, numVoices> voiceLevel { 0.9f, 0.8f, 0.7f, 0.6f, 0.6f, 0.7f, 0.6f, 0.6f };
        std::array<float, numVoices> voiceTune {};
        std::array<float, numVoices> voiceDecay {};

        float playMode = 0.0f;      // Off: MIDI notes only
        float pattern = 0.0f;       // User
        float tempo = 120.0f;       // Free mode
        float swing = 0.0f;
        float length = 16.0f;

        float gatedSend = 0.0f, gatedSize = 0.6f, gatedHold = 0.3f, gatedRelease = 0.03f;
        float echoSend = 0.0f, echoSync = 2.0f, echoFeedback = 0.4f;
        float level = 0.8f;

        // The user pattern: [voice][step], 1 = hit
        std::array<std::array<float, numSteps>, numVoices> user {};
    };

    /** The "Mama-Style Gated" setup applied by the UI button (pattern + sends + tempo). */
    inline void applyMamaSetup (Params& p) noexcept
    {
        if ((int) p.playMode == (int) PlayMode::Off)
            p.playMode = (float) PlayMode::Free; // so the button is heard at once
        p.pattern = (float) MamaPattern;
        p.tempo = 126.0f;
        p.swing = 0.0f;
        p.length = 16.0f;
        p.gatedSend = 0.8f;
        p.gatedSize = 0.7f;
        p.gatedHold = 0.32f;
        p.gatedRelease = 0.025f;
        p.echoSend = 0.45f;
        p.echoSync = 2.0f;          // dotted 1/8
        p.echoFeedback = 0.5f;
        p.voiceDecay[Snare] = 0.3f;
        p.voiceTune[Kick] = -0.15f;
    }
}
