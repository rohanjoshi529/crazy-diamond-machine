#include "FxChain.h"

namespace CrazyDiamondMachine::Fx
{
    namespace
    {
        constexpr int controlInterval = 16;
        constexpr double echoBeats[] = { 0.0, 0.25, 0.5, 0.75, 1.0 }; // Free, 1/16, 1/8, 1/8 dotted, 1/4
    }

    FxChain::FxChain()
    {
        // Pair every continuous control with its smoothed copy (done once, off the audio thread).
        std::vector<float*> targets, smoothed;
        std::vector<Kind> kinds;
        forEachFxParam (target, [&] (const Spec& s, float& field) { targets.push_back (&field); kinds.push_back (s.kind); });
        forEachFxParam (smooth, [&] (const Spec&, float& field) { smoothed.push_back (&field); });

        for (size_t i = 0; i < targets.size(); ++i)
            if (kinds[i] == Kind::Float)
                smoothPairs.emplace_back (targets[i], smoothed[i]);
    }

    void FxChain::prepare (double newSampleRate, int)
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        controlCoeff = (float) (1.0 - std::exp (-(double) controlInterval / (0.03 * sampleRate)));
        mixCoeff = (float) (1.0 - std::exp (-1.0 / (0.02 * sampleRate)));

        phaser.prepare (sampleRate);
        rotary.prepare (sampleRate);
        chorus.prepare (sampleRate);
        echo.prepare (sampleRate);
        spring.prepare (sampleRate);
        hall.prepare (sampleRate);
        gated.prepare (sampleRate);
        reset();
    }

    void FxChain::reset()
    {
        phaser.reset();
        rotary.reset();
        chorus.reset();
        echo.reset();
        spring.reset();
        hall.reset();
        gated.reset();
        wet.fill (0.0f);
        active.fill (false);
        controlCounter = 0;
        firstUpdate = true;
    }

    void FxChain::updateControl (int numSamples) noexcept
    {
        for (auto& [t, s] : smoothPairs)
            *s = firstUpdate || std::abs (*t - *s) < 1.0e-6f ? *t : *s + (*t - *s) * controlCoeff; // lands exactly (no denormal crawl)

        // Switches are not smoothed here: the effects glide them (rotor inertia, head gains).
        smooth.rotaryFast = target.rotaryFast;
        smooth.echoHeads = target.echoHeads;
        smooth.echoSync = target.echoSync;
        firstUpdate = false;

        const float mixes[numEffects] = { target.phaserMix, target.rotaryMix, target.chorusMix, target.echoMix,
                                          target.springMix, target.hallMix, target.gatedMix };
        const float bypasses[numEffects] = { target.phaserBypass, target.rotaryBypass, target.chorusBypass, target.echoBypass,
                                             target.springBypass, target.hallBypass, target.gatedBypass };
        for (size_t e = 0; e < (size_t) numEffects; ++e)
            wetTarget[e] = isOn (bypasses[e]) ? std::clamp (mixes[e], 0.0f, 1.0f) : 0.0f;

        const auto& p = smooth;
        phaser.update (numSamples, p.phaserRate, p.phaserDepth, p.phaserFeedback);
        rotary.update (numSamples, p.rotaryFast >= 0.5f, p.rotaryDrive, p.rotaryBalance, p.rotarySpread);

        const int sync = std::clamp ((int) std::lround (p.echoSync), 0, 4);
        const double spacing = sync == 0 ? (double) p.echoTime : echoBeats[sync] * 60.0 / tempo;
        echo.update ((int) std::lround (p.echoHeads), spacing, p.echoSwell, p.echoTone, p.echoWow);

        spring.setParameters (p.springDecay, p.springTone);
        hall.set (p.hallSize, p.hallDecay, p.hallDamping, p.hallPreDelay);
        gated.update (p.gatedSize, p.gatedHold, p.gatedRelease, p.gatedThreshold);
    }

    void FxChain::process (float* left, float* right, int numSamples) noexcept
    {
        for (int i = 0; i < numSamples; ++i)
        {
            if (controlCounter <= 0)
            {
                updateControl (controlInterval);
                controlCounter = controlInterval;
            }
            --controlCounter;

            float l = left[i];
            float r = right != nullptr ? right[i] : l;

            for (size_t e = 0; e < (size_t) numEffects; ++e)
            {
                wet[e] += (wetTarget[e] - wet[e]) * mixCoeff;

                const bool wanted = wetTarget[e] > 0.0f || wet[e] > 1.0e-5f;
                if (! wanted)
                {
                    active[e] = false;
                    wet[e] = 0.0f;
                    continue; // fully bypassed: the signal passes untouched
                }

                if (! active[e])
                {
                    // Coming back from bypass: start from silence, not an old tail.
                    switch ((Effect) e)
                    {
                        case Phaser: phaser.reset(); break;
                        case Rotary: rotary.reset(); break;
                        case Chorus: chorus.reset(); break;
                        case Echo:   echo.reset(); break;
                        case Spring: spring.reset(); break;
                        case Hall:   hall.reset(); break;
                        case Gated:  gated.reset(); break;
                    }
                    active[e] = true;
                }

                float wl = l, wr = r;
                switch ((Effect) e)
                {
                    case Phaser: wl = phaser.process (0, l); wr = phaser.process (1, r); break;
                    case Rotary: rotary.process (l, r, wl, wr); break;
                    case Chorus: chorus.process (0.5f * (l + r), 1.0f, wl, wr); break;
                    case Echo:   echo.process (l, r, wl, wr); break;
                    case Spring:
                    {
                        float sl = 0.0f, sr = 0.0f;
                        spring.process (0.5f * (l + r), sl, sr);
                        wl = sl;
                        wr = sr;
                        break;
                    }
                    case Hall:   hall.process (l, r, wl, wr); break;
                    case Gated:  gated.process (l, r, wl, wr); break;
                }

                const float m = wet[e];
                l += (wl - l) * m;
                r += (wr - r) * m;
            }

            left[i] = right != nullptr ? l : 0.5f * (l + r);
            if (right != nullptr)
                right[i] = r;
        }
    }
}
