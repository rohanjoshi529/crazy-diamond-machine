#pragma once

#include "dsp/Denormals.h"
#include "dsp/analog/Modulators.h" // Rng
#include "dsp/guitar/Biquad.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace CrazyDiamondMachine::Rhythm
{
    using Guitar::Biquad;

    /** Voice order. Used as an index into stored parameters: APPEND only. */
    enum Voice { Kick = 0, Snare, Rim, HiHat, Cowbell, Conga, Tambourine, Guiro, numVoices };

    inline constexpr std::array<const char*, numVoices> voiceKeys { "kick", "snare", "rim", "hihat", "cowbell", "conga", "tamb", "guiro" };
    inline constexpr std::array<const char*, numVoices> voiceNames { "Kick", "Snare", "Rim", "Hi-Hat", "Cowbell", "Conga", "Tambourine", "Guiro" };

    /**
        Two-pole resonator: the digital counterpart of the bridged-T networks that make
        most analog drum-machine voices. An impulse sets it ringing at `hz` with the
        given T60; the impulse is normalised so the ring starts at the requested level.
    */
    struct Resonator
    {
        float b1 = 0.0f, b2 = 0.0f, y1 = 0.0f, y2 = 0.0f, norm = 1.0f;

        void set (double hz, double t60, double sampleRate) noexcept
        {
            const double w = 6.283185307179586 * std::clamp (hz, 20.0, 0.45 * sampleRate) / sampleRate;
            const double r = std::pow (10.0, -3.0 / (std::max (0.005, t60) * sampleRate));
            b1 = (float) (2.0 * r * std::cos (w));
            b2 = (float) (-r * r);
            norm = (float) std::sin (w);
        }

        void strike (float amount) noexcept { y1 += amount * norm; }
        float process () noexcept
        {
            const float y = b1 * y1 + b2 * y2;
            y2 = y1;
            y1 = Dsp::flushTiny (y);
            return y1;
        }
        void reset() noexcept { y1 = y2 = 0.0f; }
    };

    /** Exponential decay envelope. */
    struct Decay
    {
        float value = 0.0f, mul = 0.999f;
        void set (double seconds, double sampleRate) noexcept { mul = (float) std::pow (10.0, -3.0 / (std::max (0.003, seconds) * sampleRate)); }
        void trigger (float level) noexcept { value = level; }
        float next() noexcept { const float v = value; value = Dsp::flushTiny (value * mul); return v; }
    };

    /**
        CR-78-style voice set, built from resonators, square oscillators and filtered noise.
        Every voice is retriggerable (a new hit restarts it). Real-time safe, no allocation.
    */
    class DrumKit
    {
    public:
        struct VoiceSettings { float level = 0.8f, tune = 0.0f, decay = 0.0f; }; // tune / decay in -1..1

        void prepare (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate;
            snareNoiseHp.set (Biquad::Type::HighPass, 1800.0, 0.7, 0.0, sampleRate);
            hatHp.set (Biquad::Type::HighPass, 7000.0, 0.7, 0.0, sampleRate);
            hatBp.set (Biquad::Type::BandPass, 10000.0, 1.2, 0.0, sampleRate);
            cowbellBp.set (Biquad::Type::BandPass, 2400.0, 1.5, 0.0, sampleRate);
            tambBp.set (Biquad::Type::BandPass, 9000.0, 2.5, 0.0, sampleRate);
            guiroBp.set (Biquad::Type::BandPass, 3200.0, 3.0, 0.0, sampleRate);
            reset();
        }

        void reset() noexcept
        {
            for (auto* r : { &kick, &snareLow, &snareHigh, &rim, &rimLow, &conga })
                r->reset();
            for (auto* d : { &snareNoise, &hat, &cowbellEnv, &cowbellTail, &tambEnv, &guiroEnv, &kickClick })
                d->value = 0.0f;
            for (auto* f : { &snareNoiseHp, &hatHp, &hatBp, &cowbellBp, &tambBp, &guiroBp })
                f->reset();
            tambBurst = guiroTime = -1.0;
        }

        void setVoice (int voice, const VoiceSettings& s) noexcept { settings[(size_t) std::clamp (voice, 0, numVoices - 1)] = s; }

        /** Starts a hit. velocity 0..1. */
        void trigger (int voice, float velocity) noexcept
        {
            const auto& s = settings[(size_t) std::clamp (voice, 0, numVoices - 1)];
            const double tune = std::exp2 (std::clamp (s.tune, -1.0f, 1.0f));        // +-1 octave
            const double decay = std::exp2 (2.0 * std::clamp (s.decay, -1.0f, 1.0f)); // x0.25 .. x4
            const float amp = std::clamp (s.level, 0.0f, 1.0f) * std::clamp (velocity, 0.0f, 1.0f);

            switch (voice)
            {
                case Kick:
                    kick.set (56.0 * tune, 0.35 * decay, sampleRate);
                    kick.strike (1.6f * amp);
                    kickClick.set (0.004, sampleRate);
                    kickClick.trigger (0.25f * amp);
                    break;
                case Snare:
                    snareLow.set (185.0 * tune, 0.11 * decay, sampleRate);
                    snareHigh.set (330.0 * tune, 0.08 * decay, sampleRate);
                    snareLow.strike (0.6f * amp);
                    snareHigh.strike (0.35f * amp);
                    snareNoise.set (0.17 * decay, sampleRate);
                    snareNoise.trigger (0.7f * amp);
                    break;
                case Rim:
                    rim.set (1750.0 * tune, 0.025 * decay, sampleRate);
                    rimLow.set (500.0 * tune, 0.02 * decay, sampleRate);
                    rim.strike (0.9f * amp);
                    rimLow.strike (0.4f * amp);
                    break;
                case HiHat:
                    hatBp.set (Biquad::Type::BandPass, 10000.0 * std::min (tune, 1.8), 1.2, 0.0, sampleRate);
                    hat.set (0.045 * decay, sampleRate);
                    hat.trigger (0.9f * amp);
                    break;
                case Cowbell:
                    cowbellFreqs = { 540.0 * tune, 800.0 * tune };
                    cowbellEnv.set (0.06 * decay, sampleRate);
                    cowbellTail.set (0.35 * decay, sampleRate);
                    cowbellEnv.trigger (0.5f * amp);
                    cowbellTail.trigger (0.2f * amp);
                    break;
                case Conga:
                    conga.set (320.0 * tune, 0.22 * decay, sampleRate);
                    conga.strike (1.0f * amp);
                    break;
                case Tambourine:
                    tambEnv.set (0.06 * decay, sampleRate);
                    tambLevel = 0.6f * amp;
                    tambEnv.trigger (tambLevel);
                    tambBurst = 0.0; // jingles: a few rapid re-strikes
                    tambDecay = decay;
                    break;
                case Guiro:
                    guiroEnv.set (0.012, sampleRate);
                    guiroLevel = 0.6f * amp;
                    guiroTime = 0.0; // a scrape: a train of short bursts, speeding up
                    guiroLength = 0.16 * decay;
                    guiroNextTick = 0.0;
                    break;
                default:
                    break;
            }
        }

        /** One stereo sample of the whole kit (before level/sends). */
        void process (float& left, float& right) noexcept
        {
            const float dt = (float) (1.0 / sampleRate);
            std::array<float, numVoices> v {};

            v[Kick] = kick.process() + kickClick.next() * rng.bipolar();

            v[Snare] = snareLow.process() + snareHigh.process() + snareNoiseHp.process (rng.bipolar()) * snareNoise.next();

            v[Rim] = rim.process() + rimLow.process();

            v[HiHat] = hatBp.process (hatHp.process (rng.bipolar())) * hat.next() * 2.0f;

            if (cowbellEnv.value > 1.0e-5f || cowbellTail.value > 1.0e-5f)
            {
                cowbellPhase[0] += cowbellFreqs[0] / sampleRate;  cowbellPhase[0] -= std::floor (cowbellPhase[0]);
                cowbellPhase[1] += cowbellFreqs[1] / sampleRate;  cowbellPhase[1] -= std::floor (cowbellPhase[1]);
                const float squares = (cowbellPhase[0] < 0.5 ? 1.0f : -1.0f) + (cowbellPhase[1] < 0.5 ? 1.0f : -1.0f);
                v[Cowbell] = cowbellBp.process (squares) * (cowbellEnv.next() + cowbellTail.next());
            }

            v[Conga] = conga.process();

            if (tambBurst >= 0.0)
            {
                // Re-strike at 0, 14 and 30 ms with falling level: the jingles shaking.
                const double before = tambBurst;
                tambBurst += dt;
                if ((before < 0.014 && tambBurst >= 0.014) || (before < 0.030 && tambBurst >= 0.030))
                    tambEnv.trigger (tambEnv.value + tambLevel * (tambBurst < 0.02 ? 0.7f : 0.45f));
                if (tambBurst > 0.05)
                {
                    tambBurst = -1.0;
                    tambEnv.set (0.12 * tambDecay, sampleRate); // longer ring after the shake
                }
            }
            v[Tambourine] = tambBp.process (rng.bipolar()) * tambEnv.next() * 2.0f;

            if (guiroTime >= 0.0)
            {
                guiroTime += dt;
                if (guiroTime >= guiroNextTick)
                {
                    guiroEnv.trigger (guiroLevel);
                    const double progress = guiroTime / std::max (0.02, guiroLength);
                    guiroNextTick = guiroTime + 0.022 - 0.01 * progress; // the scrape speeds up
                }
                if (guiroTime > guiroLength)
                    guiroTime = -1.0;
            }
            v[Guiro] = guiroBp.process (rng.bipolar()) * guiroEnv.next() * 2.5f;

            float l = 0.0f, r = 0.0f;
            for (size_t i = 0; i < (size_t) numVoices; ++i)
            {
                const float pan = pans[i];
                l += v[i] * (1.0f - std::max (0.0f, pan));
                r += v[i] * (1.0f + std::min (0.0f, pan));
            }
            left = l;
            right = r;
        }

    private:
        static constexpr std::array<float, numVoices> pans { 0.0f, 0.0f, 0.2f, 0.35f, -0.25f, -0.35f, 0.45f, -0.15f };

        double sampleRate = 44100.0;
        Analog::Rng rng { 0xC78u };
        std::array<VoiceSettings, numVoices> settings {};

        Resonator kick, snareLow, snareHigh, rim, rimLow, conga;
        Decay kickClick, snareNoise, hat, cowbellEnv, cowbellTail, tambEnv, guiroEnv;
        Biquad snareNoiseHp, hatHp, hatBp, cowbellBp, tambBp, guiroBp;

        std::array<double, 2> cowbellFreqs { 540.0, 800.0 }, cowbellPhase { 0.0, 0.0 };
        double tambBurst = -1.0, tambDecay = 1.0;
        float tambLevel = 0.0f, guiroLevel = 0.0f;
        double guiroTime = -1.0, guiroLength = 0.16, guiroNextTick = 0.0;
    };
}
