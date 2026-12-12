#pragma once

#include <algorithm>

namespace CrazyDiamondMachine::Ems
{
    /**
        VCS3 / Synthi trapezoid envelope: linear Attack, On (hold), linear Decay, then an
        Off time. While the gate is held it stays in On; with Repeat enabled it cycles
        (Attack -> On -> Decay -> Off -> Attack) for as long as the gate is held.
    */
    class TrapezoidEnvelope
    {
    public:
        enum class Stage { Idle, Attack, On, Decay, Off };

        void setSampleRate (double sampleRate) noexcept { dt = 1.0f / (float) (sampleRate > 0.0 ? sampleRate : 44100.0); }

        void setParameters (float attackSec, float onSec, float decaySec, float offSec, bool shouldRepeat) noexcept
        {
            attack = std::max (attackSec, 0.0005f);
            onTime = std::max (onSec, 0.0f);
            decay = std::max (decaySec, 0.0005f);
            offTime = std::max (offSec, 0.0005f);
            repeat = shouldRepeat;
        }

        void trigger() noexcept
        {
            gate = true;
            stage = Stage::Attack;
        }

        void release() noexcept { gate = false; }

        void reset() noexcept
        {
            stage = Stage::Idle;
            value = 0.0f;
            gate = false;
            timer = 0.0f;
        }

        bool isActive() const noexcept { return stage != Stage::Idle; }
        float getValue() const noexcept { return value; }

        float next() noexcept
        {
            switch (stage)
            {
                case Stage::Attack:
                    value += dt / attack;
                    if (value >= 1.0f)
                    {
                        value = 1.0f;
                        stage = Stage::On;
                        timer = onTime;
                    }
                    break;

                case Stage::On:
                    timer -= dt;
                    if (timer <= 0.0f && ! gate)
                        stage = Stage::Decay;
                    else if (timer <= 0.0f && repeat)
                        stage = Stage::Decay;
                    break;

                case Stage::Decay:
                    value -= dt / decay;
                    if (value <= 0.0f)
                    {
                        value = 0.0f;
                        if (repeat && gate)
                        {
                            stage = Stage::Off;
                            timer = offTime;
                        }
                        else
                        {
                            stage = Stage::Idle;
                        }
                    }
                    break;

                case Stage::Off:
                    timer -= dt;
                    if (! gate)
                        stage = Stage::Idle;
                    else if (timer <= 0.0f)
                        stage = Stage::Attack;
                    break;

                case Stage::Idle:
                default:
                    break;
            }

            return value;
        }

    private:
        Stage stage = Stage::Idle;
        float value = 0.0f, timer = 0.0f, dt = 1.0f / 44100.0f;
        float attack = 0.01f, onTime = 0.1f, decay = 0.4f, offTime = 0.5f;
        bool repeat = false, gate = false;
    };
}
