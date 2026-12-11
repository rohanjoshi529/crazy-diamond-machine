#pragma once

#include <algorithm>
#include <cmath>

namespace CrazyDiamondMachine::Analog
{
    enum class Wave { Saw = 0, Pulse = 1, Triangle = 2 };

    /**
        Band-limited oscillator using two-sided polyBLEP step correction.

        Every discontinuity (saw reset, pulse edges and hard-sync resets) is corrected with the
        same polyBLEP residual, applied across the sample before and after the step. That needs
        one sample of latency, so output is delayed by one sample. Real-time safe.
    */
    class BlepOscillator
    {
    public:
        void reset (double startPhase = 0.0) noexcept
        {
            phase = startPhase - std::floor (startPhase);
            held = 0.0f;
        }

        double getPhase() const noexcept { return phase; }

        /**
            inc:        frequency in cycles per sample (clamped to (0, 0.5]).
            syncAt:     fraction [0, 1) of this sample at which a hard-sync reset happens, or < 0 for none.
            wrappedAt:  receives the fraction of this sample at which this oscillator wrapped,
                        or -1. Pass it as syncAt to a slave oscillator.
        */
        float process (double inc, Wave wave, float pulseWidth, double syncAt, double& wrappedAt) noexcept
        {
            inc = std::clamp (inc, 1.0e-7, 0.5);
            const double pw = std::clamp ((double) pulseWidth, 0.02, 0.98);

            wrappedAt = -1.0;
            float prevCorr = 0.0f, curCorr = 0.0f;

            if (syncAt >= 0.0 && syncAt < 1.0)
            {
                advance (syncAt * inc, 0.0, inc, wave, pw, prevCorr, curCorr, wrappedAt);

                const float jump = naive (0.0, wave, pw) - naive (phase, wave, pw);
                addStep (jump, syncAt, prevCorr, curCorr);
                phase = 0.0;

                double ignored = -1.0;
                advance ((1.0 - syncAt) * inc, syncAt, inc, wave, pw, prevCorr, curCorr, ignored);
            }
            else
            {
                advance (inc, 0.0, inc, wave, pw, prevCorr, curCorr, wrappedAt);
            }

            const float out = held + prevCorr;
            held = naive (phase, wave, pw) + curCorr;
            return out;
        }

    private:
        static float naive (double p, Wave wave, double pw) noexcept
        {
            switch (wave)
            {
                case Wave::Saw:      return (float) (2.0 * p - 1.0);
                case Wave::Pulse:    return p < pw ? 1.0f : -1.0f;
                case Wave::Triangle:
                default:             return (float) (1.0 - 4.0 * std::abs (p - 0.5));
            }
        }

        /** A step of height h at time (n-1 + f), with f in [0, 1]. */
        static void addStep (float h, double f, float& prevCorr, float& curCorr) noexcept
        {
            f = std::clamp (f, 0.0, 1.0);
            const auto a = (float) (1.0 - f);
            const auto b = (float) f;
            prevCorr += h * a * a * 0.5f;
            curCorr  -= h * b * b * 0.5f;
        }

        /** Advances the phase by dp over a segment starting at tStart, correcting any edges inside it. */
        void advance (double dp, double tStart, double inc, Wave wave, double pw,
                      float& prevCorr, float& curCorr, double& wrappedAt) noexcept
        {
            const double p0 = phase;
            double p1 = p0 + dp;

            if (wave == Wave::Pulse && p0 < pw && p1 >= pw)
                addStep (-2.0f, tStart + (pw - p0) / inc, prevCorr, curCorr);

            if (p1 >= 1.0)
            {
                const double f = tStart + (1.0 - p0) / inc;

                if (wave == Wave::Saw)
                    addStep (-2.0f, f, prevCorr, curCorr);
                else if (wave == Wave::Pulse)
                    addStep (2.0f, f, prevCorr, curCorr);

                wrappedAt = std::clamp (f, 0.0, 0.999999);
                p1 -= 1.0;

                if (wave == Wave::Pulse && p1 >= pw)
                    addStep (-2.0f, tStart + (1.0 - p0 + pw) / inc, prevCorr, curCorr);
            }

            phase = p1;
        }

        double phase = 0.0;
        float held = 0.0f;
    };
}
