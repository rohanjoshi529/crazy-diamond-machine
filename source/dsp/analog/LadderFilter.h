#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace CrazyDiamondMachine::Analog
{
    enum class FilterType
    {
        Moog = 0, // MINI: 24 dB transistor ladder, input saturation, deep and fat
        Arp  = 1, // ARP:  4072-style 4-pole, brighter and thinner, clipped resonance loop
        Cem  = 2  // PROPHET: CEM3320-style OTA cascade, per-stage saturation, smoother resonance
    };

    /** Rational tanh approximation, exact at 0, saturating to +/-1 at |x| >= 3. */
    inline float fastTanh (float x) noexcept
    {
        x = std::clamp (x, -3.0f, 3.0f);
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    inline float softClip (float x) noexcept
    {
        return x / (1.0f + std::abs (x));
    }

    /**
        Zero-delay-feedback (TPT) 4-pole ladder with three analog characters.

        The linear feedback loop is solved exactly each sample, and every nonlinearity is
        bounded, so the filter stays stable at any resonance, cutoff and sample rate. At
        maximum resonance it self-oscillates with bounded amplitude.
    */
    class LadderFilter
    {
    public:
        static constexpr float maxG = 6.3f; // tan (0.45 * pi): cutoff capped at 0.45 * sampleRate

        void setSampleRate (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
            hpCoeff = (float) (1.0 - std::exp (-2.0 * 3.14159265358979 * 90.0 / sampleRate));
            reset();
        }

        void reset() noexcept
        {
            s = {};
            hpState = 0.0f;
        }

        void setType (FilterType newType) noexcept { type = newType; }

        void setCutoff (float hz) noexcept
        {
            const double fc = std::clamp ((double) hz, 10.0, 0.45 * sampleRate);
            setG ((float) std::tan (3.14159265358979 * fc / sampleRate));
        }

        void setG (float newG) noexcept { g = std::clamp (newG, 1.0e-5f, maxG); }
        float getG() const noexcept { return g; }

        void setResonance (float r) noexcept { resonance = std::clamp (r, 0.0f, 1.0f); }
        void setDrive (float d) noexcept { drive = std::clamp (d, 0.0f, 1.0f); }

        float process (float x) noexcept
        {
            const float G = g / (1.0f + g);
            const float beta = 1.0f / (1.0f + g);
            const float G2 = G * G;
            const float G4 = G2 * G2;
            const float S = beta * (G2 * G * s[0] + G2 * s[1] + G * s[2] + s[3]);
            const float driveGain = 1.0f + 6.0f * drive;

            float in = 0.0f, outGain = 1.0f;
            bool saturateStages = false;

            switch (type)
            {
                case FilterType::Moog:
                {
                    const float k = 4.3f * resonance;
                    const float u = x * driveGain;
                    const float y4 = (G4 * u + S) / (1.0f + k * G4);
                    in = fastTanh (u - k * y4);
                    outGain = 1.0f + 0.15f * k;
                    break;
                }

                case FilterType::Arp:
                {
                    const float k = 4.4f * resonance;
                    hpState += hpCoeff * (x - hpState); // thin out the lows before the ladder
                    const float u = (x - hpState) * (1.0f + 3.0f * drive);
                    const float y4 = (G4 * u + S) / (1.0f + k * G4);
                    // Input stage clips; the resonance loop clips with headroom (bounded to +/-2),
                    // so self-oscillation is strong but can never run away.
                    in = 1.5f * fastTanh (u * 0.6667f) - 2.0f * fastTanh (0.5f * k * y4);
                    outGain = 1.0f;
                    break;
                }

                case FilterType::Cem:
                default:
                {
                    const float k = 4.1f * resonance;
                    const float u = x * driveGain;
                    const float y4 = (G4 * u + S) / (1.0f + k * G4);
                    in = u - k * fastTanh (y4);
                    outGain = 1.0f + 0.25f * k;
                    saturateStages = true;
                    break;
                }
            }

            for (auto& state : s)
            {
                const float stageIn = saturateStages ? fastTanh (in * 0.8f) * 1.25f : in;
                const float v = (stageIn - state) * G;
                const float y = v + state;
                state = y + v;
                in = y;
            }

            return in * outGain;
        }

    private:
        double sampleRate = 44100.0;
        FilterType type = FilterType::Moog;
        std::array<float, 4> s {};
        float g = 0.1f;
        float resonance = 0.0f;
        float drive = 0.0f;
        float hpCoeff = 0.0f;
        float hpState = 0.0f;
    };
}
