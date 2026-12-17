#pragma once

#include "dsp/Denormals.h"
#include "dsp/analog/LadderFilter.h" // fastTanh
#include <algorithm>
#include <array>
#include <cmath>

namespace CrazyDiamondMachine::Ems
{
    /**
        VCS3-style 18 dB/oct diode filter: a zero-delay-feedback 3-pole cascade with an
        asymmetric (diode-like) clipper in the resonance loop and noise-driven cutoff
        jitter that grows with resonance, so it gets gritty and unstable near the top.
        Every nonlinearity is bounded, so it can't run away; it self-oscillates at full
        resonance.
    */
    class DiodeFilter
    {
    public:
        static constexpr float maxG = 6.3f; // cutoff capped at 0.45 * sampleRate

        void setSampleRate (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
            jitterCoeff = (float) (1.0 - std::exp (-2.0 * 3.14159265358979 * 40.0 / sampleRate));
            reset();
        }

        void reset() noexcept
        {
            s = {};
            jitter = 0.0f;
        }

        void setCutoff (float hz) noexcept
        {
            const double fc = std::clamp ((double) hz, 10.0, 0.45 * sampleRate);
            g = std::clamp ((float) std::tan (3.14159265358979 * fc / sampleRate), 1.0e-5f, maxG);
        }

        void setResonance (float r) noexcept { resonance = std::clamp (r, 0.0f, 1.0f); }

        /** noise: a white noise sample in [-1, 1] used for the analog instability. */
        float process (float x, float noise) noexcept
        {
            using Analog::fastTanh;

            // Slow, resonance-dependent cutoff wobble (component instability).
            jitter += jitterCoeff * (noise - jitter);
            const float r3 = resonance * resonance * resonance;
            const float gEff = std::clamp (g * (1.0f + 0.25f * r3 * jitter), 1.0e-5f, maxG);

            const float G = gEff / (1.0f + gEff);
            const float beta = 1.0f / (1.0f + gEff);
            const float G3 = G * G * G;
            const float S = beta * (G * G * s[0] + G * s[1] + s[2]);

            const float k = 9.0f * resonance; // 3-pole loop oscillates above ~8
            const float u = x * 1.5f;
            const float y3 = (G3 * u + S) / (1.0f + k * G3);

            // Asymmetric diode-style loop clipper, bounded to about +/-2.3.
            constexpr float bias = 0.15f;
            const float fb = 2.0f * (fastTanh (0.5f * k * y3 + bias) - fastTanh (bias));
            float in = 1.2f * fastTanh (u * 0.8f) - fb;

            for (auto& state : s)
            {
                const float v = (in - state) * G;
                const float y = v + state;
                state = Dsp::flushTiny (y + v);
                in = y;
            }

            return in * (1.0f + 0.1f * k);
        }

    private:
        double sampleRate = 44100.0;
        std::array<float, 3> s {};
        float g = 0.1f;
        float resonance = 0.0f;
        float jitter = 0.0f, jitterCoeff = 0.01f;
    };
}
