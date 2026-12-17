#pragma once

namespace CrazyDiamondMachine::Fx
{
    inline constexpr const char* echoHeadNames = "1|2|3|4|1+2|2+3|3+4|1+3|2+4|1+2+3|2+3+4|1+2+3+4";
    inline constexpr const char* echoSyncNames = "Free|1/16|1/8|1/8 Dotted|1/4";

    /**
        Plain snapshot of every global effect control. Member defaults ARE the parameter
        defaults: every effect starts bypassed, so existing sounds are unchanged.
    */
    struct Params
    {
        // 1. Phaser
        float phaserBypass = 1.0f, phaserMix = 0.5f, phaserRate = 0.4f, phaserDepth = 0.7f, phaserFeedback = 0.4f;
        // 2. Rotary speaker
        float rotaryBypass = 1.0f, rotaryMix = 1.0f, rotaryFast = 0.0f, rotaryDrive = 0.2f, rotaryBalance = 0.55f, rotarySpread = 0.8f;
        // 3. Ensemble chorus
        float chorusBypass = 1.0f, chorusMix = 0.6f;
        // 4. Multi-head echo
        float echoBypass = 1.0f, echoMix = 0.35f, echoHeads = 9.0f, echoSync = 0.0f, echoTime = 0.18f,
              echoSwell = 0.35f, echoTone = 0.0f, echoWow = 0.3f;
        // 5. Spring reverb
        float springBypass = 1.0f, springMix = 0.3f, springDecay = 0.6f, springTone = 0.5f;
        // 6. Hall reverb
        float hallBypass = 1.0f, hallMix = 0.3f, hallSize = 0.7f, hallDecay = 3.5f, hallDamping = 0.4f, hallPreDelay = 0.02f;
        // 7. Gated reverb
        float gatedBypass = 1.0f, gatedMix = 0.5f, gatedSize = 0.6f, gatedHold = 0.25f, gatedRelease = 0.04f, gatedThreshold = -30.0f;
    };

    enum class Kind { Float, Bool, Choice };

    struct Spec
    {
        const char* key;    // STABLE: forms the parameter ID "fx_<key>"
        const char* name;
        Kind kind;
        float min, max;
        float centre;       // skew centre for Float (0 = linear)
        const char* choices;
    };

    /** The single list of global effect parameters. APPEND only. */
    template <typename Fn>
    void forEachFxParam (Params& p, Fn&& fn)
    {
        const auto F = Kind::Float, B = Kind::Bool, C = Kind::Choice;

        fn (Spec { "phaser_bypass", "Phaser Bypass", B, 0, 1, 0, nullptr }, p.phaserBypass);
        fn (Spec { "phaser_mix", "Phaser Mix", F, 0, 1, 0, nullptr }, p.phaserMix);
        fn (Spec { "phaser_rate", "Phaser Rate", F, 0.02f, 8, 0.5f, nullptr }, p.phaserRate);
        fn (Spec { "phaser_depth", "Phaser Depth", F, 0, 1, 0, nullptr }, p.phaserDepth);
        fn (Spec { "phaser_feedback", "Phaser Feedback", F, 0, 1, 0, nullptr }, p.phaserFeedback);

        fn (Spec { "rotary_bypass", "Rotary Bypass", B, 0, 1, 0, nullptr }, p.rotaryBypass);
        fn (Spec { "rotary_mix", "Rotary Mix", F, 0, 1, 0, nullptr }, p.rotaryMix);
        fn (Spec { "rotary_fast", "Rotary Fast", B, 0, 1, 0, nullptr }, p.rotaryFast);
        fn (Spec { "rotary_drive", "Rotary Drive", F, 0, 1, 0, nullptr }, p.rotaryDrive);
        fn (Spec { "rotary_balance", "Rotary Horn/Drum", F, 0, 1, 0, nullptr }, p.rotaryBalance);
        fn (Spec { "rotary_spread", "Rotary Spread", F, 0, 1, 0, nullptr }, p.rotarySpread);

        fn (Spec { "chorus_bypass", "Chorus Bypass", B, 0, 1, 0, nullptr }, p.chorusBypass);
        fn (Spec { "chorus_mix", "Chorus Mix", F, 0, 1, 0, nullptr }, p.chorusMix);

        fn (Spec { "echo_bypass", "Echo Bypass", B, 0, 1, 0, nullptr }, p.echoBypass);
        fn (Spec { "echo_mix", "Echo Mix", F, 0, 1, 0, nullptr }, p.echoMix);
        fn (Spec { "echo_heads", "Echo Heads", C, 0, 11, 0, echoHeadNames }, p.echoHeads);
        fn (Spec { "echo_sync", "Echo Sync", C, 0, 4, 0, echoSyncNames }, p.echoSync);
        fn (Spec { "echo_time", "Echo Head Spacing", F, 0.03f, 0.6f, 0.15f, nullptr }, p.echoTime);
        fn (Spec { "echo_swell", "Echo Swell", F, 0, 1, 0, nullptr }, p.echoSwell);
        fn (Spec { "echo_tone", "Echo Tone", F, -1, 1, 0, nullptr }, p.echoTone);
        fn (Spec { "echo_wow", "Echo Wow", F, 0, 1, 0, nullptr }, p.echoWow);

        fn (Spec { "spring_bypass", "Spring Bypass", B, 0, 1, 0, nullptr }, p.springBypass);
        fn (Spec { "spring_mix", "Spring Mix", F, 0, 1, 0, nullptr }, p.springMix);
        fn (Spec { "spring_decay", "Spring Decay", F, 0, 1, 0, nullptr }, p.springDecay);
        fn (Spec { "spring_tone", "Spring Tone", F, 0, 1, 0, nullptr }, p.springTone);

        fn (Spec { "hall_bypass", "Hall Bypass", B, 0, 1, 0, nullptr }, p.hallBypass);
        fn (Spec { "hall_mix", "Hall Mix", F, 0, 1, 0, nullptr }, p.hallMix);
        fn (Spec { "hall_size", "Hall Size", F, 0, 1, 0, nullptr }, p.hallSize);
        fn (Spec { "hall_decay", "Hall Decay", F, 0.3f, 15, 3, nullptr }, p.hallDecay);
        fn (Spec { "hall_damping", "Hall Damping", F, 0, 1, 0, nullptr }, p.hallDamping);
        fn (Spec { "hall_predelay", "Hall Pre-Delay", F, 0, 0.2f, 0.04f, nullptr }, p.hallPreDelay);

        fn (Spec { "gated_bypass", "Gated Bypass", B, 0, 1, 0, nullptr }, p.gatedBypass);
        fn (Spec { "gated_mix", "Gated Mix", F, 0, 1, 0, nullptr }, p.gatedMix);
        fn (Spec { "gated_size", "Gated Size", F, 0, 1, 0, nullptr }, p.gatedSize);
        fn (Spec { "gated_hold", "Gated Hold", F, 0.02f, 1, 0.25f, nullptr }, p.gatedHold);
        fn (Spec { "gated_release", "Gated Release", F, 0.005f, 0.5f, 0.06f, nullptr }, p.gatedRelease);
        fn (Spec { "gated_threshold", "Gated Threshold", F, -60, 0, 0, nullptr }, p.gatedThreshold);
    }
}
