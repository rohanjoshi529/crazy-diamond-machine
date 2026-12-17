#pragma once

#include "dsp/Denormals.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace CrazyDiamondMachine::Ems
{
    /**
        Two-tank spring reverb (one tank per output side). Each tank is a feedback delay
        whose loop runs through a chain of first-order allpasses: the dispersion gives the
        characteristic spring "chirp" and drip. Loop gain stays below 1, so it is always
        stable. Buffers are allocated in prepare(); process() is real-time safe.
    */
    class SpringReverb
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate > 0.0 ? sampleRate : 44100.0;
            const double lengthsMs[2] = { 33.7, 41.3 };

            for (size_t t = 0; t < tanks.size(); ++t)
            {
                auto& tank = tanks[t];
                tank.length = std::max (1, (int) (lengthsMs[t] * 0.001 * sr));
                tank.buffer.assign ((size_t) tank.length, 0.0f);
            }

            reset();
        }

        void reset() noexcept
        {
            for (auto& tank : tanks)
            {
                std::fill (tank.buffer.begin(), tank.buffer.end(), 0.0f);
                tank.writePos = 0;
                tank.feedback = tank.damp = 0.0f;
                tank.apX.fill (0.0f);
                tank.apY.fill (0.0f);
            }
        }

        /** decay and tone in [0, 1]. Call at control rate. */
        void setParameters (float decay, float tone) noexcept
        {
            feedbackGain = 0.3f + 0.55f * std::clamp (decay, 0.0f, 1.0f); // max 0.85 < 1
            dampCoeff = 0.15f + 0.8f * std::clamp (tone, 0.0f, 1.0f);
        }

        void process (float in, float& outLeft, float& outRight) noexcept
        {
            float outs[2] {};

            for (size_t t = 0; t < tanks.size(); ++t)
            {
                auto& tank = tanks[t];
                if (tank.buffer.empty())
                    continue;

                float x = in + tank.feedback;

                // Dispersion: first-order allpass chain, y[n] = a x[n] + x[n-1] - a y[n-1]
                const float a = t == 0 ? 0.62f : 0.66f;
                for (size_t i = 0; i < numAllpasses; ++i)
                {
                    const float y = a * x + tank.apX[i] - a * tank.apY[i];
                    tank.apX[i] = x;
                    tank.apY[i] = Dsp::flushTiny (y);
                    x = y;
                }

                const float delayed = tank.buffer[(size_t) tank.writePos];
                tank.buffer[(size_t) tank.writePos] = Dsp::flushTiny (x);
                if (++tank.writePos >= tank.length)
                    tank.writePos = 0;

                tank.damp = Dsp::flushTiny (tank.damp + dampCoeff * (delayed - tank.damp));
                tank.feedback = tank.damp * feedbackGain;
                outs[t] = delayed;
            }

            outLeft = outs[0];
            outRight = outs[1];
        }

    private:
        static constexpr size_t numAllpasses = 10;

        struct Tank
        {
            std::vector<float> buffer;
            int length = 1, writePos = 0;
            float feedback = 0.0f, damp = 0.0f;
            std::array<float, numAllpasses> apX {}, apY {};
        };

        double sr = 44100.0;
        std::array<Tank, 2> tanks;
        float feedbackGain = 0.6f;
        float dampCoeff = 0.5f;
    };
}
