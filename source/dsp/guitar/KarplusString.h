#pragma once

#include "dsp/analog/LadderFilter.h" // fastTanh
#include "dsp/analog/Modulators.h"   // Rng
#include <algorithm>
#include <cmath>
#include <vector>

namespace CrazyDiamondMachine::Guitar
{
    /**
        Extended Karplus-Strong string.

        - The loop is a delay line read with cubic Lagrange interpolation, so the pitch can
          glide and bend continuously without clicks.
        - Loop filter: one-pole low-pass (string damping, frequency-dependent loss) and a
          loss gain set from the T60 sustain time. The filter's group delay is subtracted
          from the delay length so the string stays in tune.
        - Pluck: one period of noise, low-passed by pick brightness and comb-filtered at the
          pick position (a pick at 1/n of the string cancels every nth harmonic).
        - Pickups: comb taps at the pickup's distance from the bridge (see pickupOutput()).
        - The loop has a gentle soft limiter so energy injected by amp feedback stays bounded.

        Buffers are allocated in prepare() only. Real-time safe.
    */
    class KarplusString
    {
    public:
        static constexpr double minFrequency = 20.0;

        void prepare (double newSampleRate)
        {
            sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;

            size_t size = 1;
            while (size < (size_t) (sampleRate / minFrequency) + 8)
                size <<= 1;

            buffer.assign (size, 0.0f);
            mask = size - 1;
            excitation.assign ((size_t) (sampleRate / minFrequency) + 8, 0.0f);
            scratch.assign (excitation.size(), 0.0f);
            reset();
        }

        void reset() noexcept
        {
            std::fill (buffer.begin(), buffer.end(), 0.0f);
            writeIndex = 0;
            lpState = 0.0f;
            exciteLength = excitePos = 0;
        }

        /** Highest safe frequency (the interpolator needs a few samples of delay). */
        double maxFrequency() const noexcept { return sampleRate / 6.0; }

        void setFrequency (double hz) noexcept
        {
            frequency = std::clamp (hz, minFrequency, maxFrequency());
            period = sampleRate / frequency;
        }

        double getPeriod() const noexcept { return period; }

        /** sustainSeconds = T60 of the low partials; damping 0..1 dulls the tone as it decays. */
        void setDecay (double sustainSeconds, float damping) noexcept
        {
            lpCoeff = std::clamp (damping, 0.0f, 1.0f) * 0.6f;
            const double t60 = std::max (0.05, sustainSeconds);
            loss = (float) std::pow (10.0, -3.0 / (t60 * frequency));
        }

        /** Starts a pluck. amplitude 0..1, brightness 0..1, pickPosition = fraction of the string from the bridge. */
        void pluck (float amplitude, float brightness, float pickPosition, Analog::Rng& rng) noexcept
        {
            const int n = std::clamp ((int) std::lround (period), 2, (int) excitation.size());
            const float c = 0.08f + 0.92f * std::clamp (brightness, 0.0f, 1.0f);

            float state = 0.0f;
            for (int i = 0; i < n; ++i)
            {
                state += c * (rng.bipolar() - state);
                scratch[(size_t) i] = state;
            }

            // Pick-position comb, circular over the period (the loop repeats it): e[i] - e[i - M].
            // A pick at 1/k of the string cancels every kth harmonic. The result has zero mean.
            const int m = std::clamp ((int) std::lround (std::clamp (pickPosition, 0.02f, 0.5f) * n), 1, n - 1);
            float peak = 1.0e-6f;
            for (int i = 0; i < n; ++i)
            {
                excitation[(size_t) i] = scratch[(size_t) i] - scratch[(size_t) ((i - m + n) % n)];
                peak = std::max (peak, std::abs (excitation[(size_t) i]));
            }

            const float scale = std::clamp (amplitude, 0.0f, 1.0f) / peak;
            for (int i = 0; i < n; ++i)
                excitation[(size_t) i] *= scale;

            exciteLength = n;
            excitePos = 0;
        }

        /** One sample. externalInput is added into the loop (amp feedback). Returns the string's displacement sample. */
        float process (float externalInput) noexcept
        {
            const double delay = std::max (3.0, period - lpCoeff / (1.0 - lpCoeff));
            const float delayed = readDelayed (delay);

            lpState += (1.0f - lpCoeff) * (delayed - lpState);
            float v = lpState * loss + externalInput;

            if (excitePos < exciteLength)
                v += excitation[(size_t) excitePos++];

            v = 2.5f * Analog::fastTanh (v * (1.0f / 2.5f)); // soft limit: nearly linear at pluck levels, caps feedback

            buffer[writeIndex & mask] = v;
            ++writeIndex;
            return v;
        }

        /** Pickup output: the displacement minus its reflection, for a pickup at a fraction of the string from the bridge. */
        float pickupOutput (float pickupPosition) const noexcept
        {
            const double lag = std::max (1.0, (double) pickupPosition * period);
            const float now = buffer[(writeIndex - 1) & mask];
            return now - readAt ((double) (writeIndex - 1) - lag);
        }

    private:
        float readDelayed (double delay) const noexcept
        {
            return readAt ((double) writeIndex - delay);
        }

        /** Cubic Lagrange interpolation at an absolute (fractional) write-index position. */
        float readAt (double position) const noexcept
        {
            const double base = std::floor (position);
            const auto d = (float) (position - base);
            const auto i = (size_t) (long long) base;

            const float xm1 = buffer[(i - 1) & mask];
            const float x0  = buffer[i & mask];
            const float x1  = buffer[(i + 1) & mask];
            const float x2  = buffer[(i + 2) & mask];

            const float dm1 = d - 1.0f, dm2 = d - 2.0f, dp1 = d + 1.0f;
            return -d * dm1 * dm2 * (1.0f / 6.0f) * xm1
                 + dp1 * dm1 * dm2 * 0.5f * x0
                 - dp1 * d * dm2 * 0.5f * x1
                 + dp1 * d * dm1 * (1.0f / 6.0f) * x2;
        }

        double sampleRate = 44100.0;
        std::vector<float> buffer, excitation, scratch;
        size_t mask = 0;
        size_t writeIndex = 0;

        double frequency = 110.0, period = 400.0;
        float lpCoeff = 0.2f, lpState = 0.0f, loss = 0.999f;
        int exciteLength = 0, excitePos = 0;
    };
}
