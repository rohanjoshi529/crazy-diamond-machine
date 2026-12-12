#pragma once

#include <array>

namespace CrazyDiamondMachine::Combo
{
    /** Models. The index is stored in a parameter: APPEND only, never reorder. */
    enum class Model { Lowrey = 0, Solina = 1, Combo = 2 };
    inline constexpr const char* modelNames = "LOWREY|SOLINA|COMBO";

    constexpr int numDrawbars = 9;

    /** Drawbar footages as multiples of the played note's frequency: 16' 5 1/3' 8' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1'. */
    inline constexpr std::array<float, numDrawbars> drawbarHarmonics { 0.5f, 1.5f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 8.0f };

    /**
        Plain snapshot of every Combo Keys control. These member defaults ARE the parameter
        defaults (the engine reads them when it builds the parameter layout).
    */
    struct Params
    {
        float model = 0.0f;
        float level = 0.8f;

        // LOWREY: layerable stops (levels), vibrato, sustain, brilliance
        float lwFlute = 0.0f;
        float lwHarpsichord = 0.8f;
        float lwVibraharp = 0.6f;
        float lwGuitar = 0.4f;
        float lwMusicBox = 0.5f;
        float lwVibratoDepth = 0.7f;   // 0..1 = 0..50 cents: the strong organ vibrato
        float lwVibratoRate = 6.3f;    // Hz
        float lwSustain = 0.6f;        // release seconds
        float lwBrilliance = 0.2f;     // -1 dark .. +1 bright

        // SOLINA: section tabs, crescendo/sustain, ensemble
        float solViolin = 1.0f;
        float solViola = 0.6f;
        float solCello = 0.6f;
        float solBass = 0.0f;
        float solCrescendo = 0.4f;     // attack seconds
        float solSustain = 1.2f;       // release seconds
        float solEnsemble = 1.0f;      // ensemble chorus amount
        float solTone = 0.0f;          // -1 dark .. +1 bright

        // COMBO: drawbars (0..8), percussion, key click
        std::array<float, numDrawbars> drawbars { 8.0f, 8.0f, 8.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
        float percOn = 1.0f;
        float percHarmonic = 1.0f;     // Second / Third
        float percDecay = 0.0f;        // Fast / Slow
        float percSoft = 0.0f;
        float keyClick = 0.4f;
        float cmVibrato = 0.0f;        // 0..1 = 0..15 cents at 6.9 Hz
        float cmDrive = 0.2f;
    };
}
