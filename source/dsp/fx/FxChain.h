#pragma once

#include "FxParams.h"
#include "FxUnits.h"
#include "dsp/combo/EnsembleChorus.h"
#include "dsp/ems/SpringReverb.h"
#include <array>
#include <vector>

namespace CrazyDiamondMachine::Fx
{
    /**
        The global effects chain, in series:
        phaser -> rotary -> ensemble chorus -> multi-head echo -> spring -> hall -> gated reverb.

        Click-free by construction:
        - each effect's wet amount is a per-sample smoothed crossfade (bypass fades it to 0);
        - every continuous control is smoothed (~30 ms) at control rate;
        - head selection, rotor speed and echo spacing have their own glides.
        A fully bypassed effect is skipped (output is exactly the input) and cleared when it
        comes back, so no stale tail replays. Real-time safe: buffers are allocated in prepare().
    */
    class FxChain
    {
    public:
        static constexpr int numEffects = 7;
        enum Effect { Phaser = 0, Rotary, Chorus, Echo, Spring, Hall, Gated };

        FxChain();
        FxChain (const FxChain&) = delete;            // holds pointers into its own members
        FxChain& operator= (const FxChain&) = delete;

        void prepare (double sampleRate, int maximumBlockSize);
        void reset();

        void setParams (const Params& p) noexcept { target = p; }
        void setTempo (double bpm) noexcept { tempo = bpm > 1.0 ? bpm : 120.0; }

        /** Processes in place. right may be nullptr (mono). */
        void process (float* left, float* right, int numSamples) noexcept;

        bool isActive (Effect e) const noexcept { return active[(size_t) e]; }
        double getRotorHornRate() const noexcept { return rotary.getHornRate(); }

    private:
        void updateControl (int numSamples) noexcept;
        static bool isOn (float bypass) noexcept { return bypass < 0.5f; }

        Params target, smooth;
        std::vector<std::pair<float*, float*>> smoothPairs; // (target field, smoothed field) for Float controls
        double sampleRate = 44100.0, tempo = 120.0;
        float controlCoeff = 0.1f, mixCoeff = 0.001f;
        int controlCounter = 0;
        bool firstUpdate = true;

        std::array<float, numEffects> wet {};      // smoothed wet amounts
        std::array<float, numEffects> wetTarget {};
        std::array<bool, numEffects> active {};

        Fx::Phaser phaser;
        Fx::Rotary rotary;
        Combo::EnsembleChorus chorus;
        MultiHeadEcho echo;
        Ems::SpringReverb spring;
        HallReverb hall;
        GatedReverb gated;
    };
}
