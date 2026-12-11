#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace CrazyDiamondMachine::Analog
{
    /** xorshift32: tiny, fast, allocation-free random numbers for the audio thread. */
    struct Rng
    {
        explicit Rng (std::uint32_t seed = 0x12345678u) noexcept : state (seed != 0 ? seed : 1u) {}

        std::uint32_t nextInt() noexcept
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return state;
        }

        float unipolar() noexcept { return (float) (nextInt() * (1.0 / 4294967295.0)); }
        float bipolar() noexcept  { return unipolar() * 2.0f - 1.0f; }

        std::uint32_t state;
    };

    enum class LfoShape { Triangle = 0, Sine = 1, Saw = 2, Square = 3, SampleAndHold = 4 };

    class Lfo
    {
    public:
        void reset() noexcept { phase = 0.0; held = 0.0f; }

        /** Advances by the given number of cycles and returns the value in [-1, 1]. */
        float advance (double cycles, LfoShape shape, Rng& rng) noexcept
        {
            phase += std::max (0.0, cycles);
            if (phase >= 1.0)
            {
                phase -= std::floor (phase);
                held = rng.bipolar();
            }

            const auto p = (float) phase;
            switch (shape)
            {
                case LfoShape::Triangle:      return 1.0f - 4.0f * std::abs (p - 0.5f);
                case LfoShape::Sine:          return std::sin (p * 6.28318530718f);
                case LfoShape::Saw:           return 1.0f - 2.0f * p;
                case LfoShape::Square:        return p < 0.5f ? 1.0f : -1.0f;
                case LfoShape::SampleAndHold:
                default:                      return held;
            }
        }

    private:
        double phase = 0.0;
        float held = 0.0f;
    };

    /** A smooth random wander in [-1, 1]: component drift for "Age" and "Slop". */
    class SlowDrift
    {
    public:
        float advance (double seconds, Rng& rng, double rateHz) noexcept
        {
            timer -= seconds;
            if (timer <= 0.0)
            {
                target = rng.bipolar();
                timer = (0.5 + rng.unipolar()) / rateHz;
            }

            value += (target - value) * (float) std::min (1.0, seconds * rateHz * 2.0);
            return value;
        }

        float getValue() const noexcept { return value; }

    private:
        float value = 0.0f, target = 0.0f;
        double timer = 0.0;
    };
}
