#pragma once

#include <algorithm>
#include <cmath>

namespace CrazyDiamondMachine::Analog
{
    /**
        RC-style ADSR. Attack charges towards an overshoot target (like a capacitor aiming
        past the comparator threshold), decay and release are exponential. "curvature" sets
        how snappy the exponential segments feel for a given time. Real-time safe.
    */
    class Envelope
    {
    public:
        enum class Stage { Idle, Attack, Decay, Sustain, Release };

        void setSampleRate (double newSampleRate) noexcept { sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0; }

        void setParameters (float attackSec, float decaySec, float sustainLevel, float releaseSec,
                            float curvature, float attackOvershoot) noexcept
        {
            sustain = std::clamp (sustainLevel, 0.0f, 1.0f);
            attackTarget = std::max (1.01f, attackOvershoot);

            const double attackX = std::log (attackTarget / (attackTarget - 1.0));
            attackCoeff  = (float) std::exp (-attackX / std::max (1.0, attackSec * sampleRate));
            decayCoeff   = (float) std::exp (-curvature / std::max (1.0, decaySec * sampleRate));
            releaseCoeff = (float) std::exp (-curvature / std::max (1.0, releaseSec * sampleRate));
        }

        /** Starts (or restarts) the attack from the current level, like an analog envelope. */
        void noteOn() noexcept { stage = Stage::Attack; }

        void noteOff() noexcept
        {
            if (stage != Stage::Idle)
                stage = Stage::Release;
        }

        void reset() noexcept
        {
            stage = Stage::Idle;
            value = 0.0f;
        }

        bool isActive() const noexcept { return stage != Stage::Idle; }
        bool isReleasing() const noexcept { return stage == Stage::Release; }
        float getValue() const noexcept { return value; }

        float next() noexcept
        {
            switch (stage)
            {
                case Stage::Attack:
                    value = attackTarget + (value - attackTarget) * attackCoeff;
                    if (value >= 1.0f)
                    {
                        value = 1.0f;
                        stage = Stage::Decay;
                    }
                    break;

                case Stage::Decay:
                    value = sustain + (value - sustain) * decayCoeff;
                    if (value - sustain < 1.0e-4f)
                        stage = Stage::Sustain;
                    break;

                case Stage::Sustain:
                    value += (sustain - value) * 0.002f; // follow sustain knob changes smoothly
                    break;

                case Stage::Release:
                    value *= releaseCoeff;
                    if (value < 1.0e-5f)
                        reset();
                    break;

                case Stage::Idle:
                default:
                    break;
            }

            return value;
        }

    private:
        double sampleRate = 44100.0;
        Stage stage = Stage::Idle;
        float value = 0.0f;
        float sustain = 1.0f;
        float attackTarget = 1.2f;
        float attackCoeff = 0.0f, decayCoeff = 0.0f, releaseCoeff = 0.0f;
    };
}
