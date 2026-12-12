#pragma once

#include <climits>
#include <cmath>

namespace CrazyDiamondMachine::Ems
{
    /**
        Synthi AKS-style step clock. Position is measured in steps (a double), so it can
        free-run or be locked to the host by setting it from the song position each block.
        tick() is called once per sample. Real-time safe.
    */
    class StepSequencer
    {
    public:
        struct Tick
        {
            bool newStep = false; // a step boundary was crossed on this sample
            bool gateHigh = false; // inside the gate-length portion of the step
            int step = 0;
        };

        /** Beats (quarter notes) per step for rate index 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32. */
        static double beatsPerStep (int rateIndex) noexcept
        {
            constexpr double table[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
            return table[rateIndex < 0 ? 0 : (rateIndex > 5 ? 5 : rateIndex)];
        }

        static double stepsPerSample (double bpm, int rateIndex, double sampleRate) noexcept
        {
            const double safeBpm = bpm > 1.0 ? bpm : 120.0;
            return safeBpm / 60.0 / beatsPerStep (rateIndex) / (sampleRate > 0.0 ? sampleRate : 44100.0);
        }

        void reset() noexcept
        {
            position = 0.0;
            lastIndex = LLONG_MIN;
        }

        /** Locks the clock to a host position (in steps). */
        void setPosition (double steps) noexcept { position = steps; }
        double getPosition() const noexcept { return position; }

        Tick tick (double increment, int numSteps, float gateLength) noexcept
        {
            Tick t;
            position += increment;

            const double whole = std::floor (position);
            const auto index = (long long) whole;
            if (index != lastIndex)
            {
                t.newStep = true;
                lastIndex = index;
            }

            const int n = numSteps < 1 ? 1 : numSteps;
            t.step = (int) (((index % n) + n) % n);
            t.gateHigh = (position - whole) < (double) gateLength;
            return t;
        }

    private:
        double position = 0.0;
        long long lastIndex = LLONG_MIN;
    };
}
