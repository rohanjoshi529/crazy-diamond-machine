#pragma once

#include "dsp/Denormals.h"
#include <algorithm>
#include <cmath>

namespace CrazyDiamondMachine::Guitar
{
    /** RBJ-cookbook biquad, transposed direct form II. Coefficients are set off the per-sample path. */
    class Biquad
    {
    public:
        enum class Type { LowPass, HighPass, BandPass, Peak, LowShelf, HighShelf };

        void set (Type type, double hz, double q, double gainDb, double sampleRate) noexcept
        {
            const double f = std::clamp (hz, 10.0, 0.45 * sampleRate);
            const double w = 2.0 * 3.14159265358979 * f / sampleRate;
            const double cw = std::cos (w), sw = std::sin (w);
            const double alpha = sw / (2.0 * std::max (0.05, q));
            const double A = std::pow (10.0, gainDb / 40.0);

            double b0 = 1, b1 = 0, b2 = 0, a0 = 1, a1 = 0, a2 = 0;

            switch (type)
            {
                case Type::LowPass:
                    b0 = (1 - cw) / 2; b1 = 1 - cw; b2 = (1 - cw) / 2;
                    a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha;
                    break;
                case Type::HighPass:
                    b0 = (1 + cw) / 2; b1 = -(1 + cw); b2 = (1 + cw) / 2;
                    a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha;
                    break;
                case Type::BandPass: // constant 0 dB peak gain
                    b0 = alpha; b1 = 0; b2 = -alpha;
                    a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha;
                    break;
                case Type::Peak:
                    b0 = 1 + alpha * A; b1 = -2 * cw; b2 = 1 - alpha * A;
                    a0 = 1 + alpha / A; a1 = -2 * cw; a2 = 1 - alpha / A;
                    break;
                case Type::LowShelf:
                {
                    const double s = 2 * std::sqrt (A) * alpha;
                    b0 = A * ((A + 1) - (A - 1) * cw + s);
                    b1 = 2 * A * ((A - 1) - (A + 1) * cw);
                    b2 = A * ((A + 1) - (A - 1) * cw - s);
                    a0 = (A + 1) + (A - 1) * cw + s;
                    a1 = -2 * ((A - 1) + (A + 1) * cw);
                    a2 = (A + 1) + (A - 1) * cw - s;
                    break;
                }
                case Type::HighShelf:
                {
                    const double s = 2 * std::sqrt (A) * alpha;
                    b0 = A * ((A + 1) + (A - 1) * cw + s);
                    b1 = -2 * A * ((A - 1) + (A + 1) * cw);
                    b2 = A * ((A + 1) + (A - 1) * cw - s);
                    a0 = (A + 1) - (A - 1) * cw + s;
                    a1 = 2 * ((A - 1) - (A + 1) * cw);
                    a2 = (A + 1) - (A - 1) * cw - s;
                    break;
                }
            }

            c0 = (float) (b0 / a0); c1 = (float) (b1 / a0); c2 = (float) (b2 / a0);
            d1 = (float) (a1 / a0); d2 = (float) (a2 / a0);
        }

        float process (float x) noexcept
        {
            const float y = c0 * x + s1;
            s1 = Dsp::flushTiny (c1 * x - d1 * y + s2);
            s2 = Dsp::flushTiny (c2 * x - d2 * y);
            return y;
        }

        void reset() noexcept { s1 = s2 = 0.0f; }

    private:
        float c0 = 1, c1 = 0, c2 = 0, d1 = 0, d2 = 0;
        float s1 = 0, s2 = 0;
    };

    /** One-pole DC blocker (~10 Hz). */
    struct DcBlocker
    {
        float r = 0.999f, x1 = 0.0f, y1 = 0.0f;
        void prepare (double sampleRate) noexcept { r = (float) std::exp (-2.0 * 3.14159265358979 * 10.0 / sampleRate); x1 = y1 = 0.0f; }
        float process (float x) noexcept { const float y = x - x1 + r * y1; x1 = x; y1 = Dsp::flushTiny (y); return y1; }
    };
}
