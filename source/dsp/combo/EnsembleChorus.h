#pragma once

#include "dsp/Denormals.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace CrazyDiamondMachine::Combo
{
    /**
        String-ensemble chorus in the style of the Solina: three bucket-brigade delay lines,
        each swept by the sum of a slow (~0.6 Hz) and a fast (~6 Hz) LFO, with the three
        lines 120 degrees apart. Line 1 feeds the left output, line 3 the right, line 2 both.
        The wet path is darkened like a BBD. Buffers are allocated in prepare() only.
    */
    class EnsembleChorus
    {
    public:
        void prepare (double newSampleRate)
        {
            sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
            buffer.assign ((size_t) std::ceil (0.03 * sampleRate) + 4, 0.0f);
            bbdCoeff = 1.0f - std::exp (-2.0f * 3.14159265f * 7500.0f / (float) sampleRate);
            reset();
        }

        void reset()
        {
            std::fill (buffer.begin(), buffer.end(), 0.0f);
            writeIndex = 0;
            slowPhase = fastPhase = 0.0;
            bbdL = bbdR = 0.0f;
        }

        /** amount 0 = dry (mono), 1 = full ensemble. */
        void process (float in, float amount, float& left, float& right) noexcept
        {
            const auto size = (int) buffer.size();
            buffer[(size_t) writeIndex] = Dsp::flushTiny (in);

            slowPhase += 0.63 / sampleRate;  slowPhase -= std::floor (slowPhase);
            fastPhase += 5.9 / sampleRate;   fastPhase -= std::floor (fastPhase);

            float lines[3];
            for (int k = 0; k < 3; ++k)
            {
                const double offset = (double) k / 3.0;
                const double ms = 7.0
                                + 2.6 * std::sin (6.283185307 * (slowPhase + offset))
                                + 0.35 * std::sin (6.283185307 * (fastPhase + offset));
                const double delay = ms * 0.001 * sampleRate;

                double readPos = (double) writeIndex - delay;
                while (readPos < 0.0)
                    readPos += size;

                const auto i0 = (int) readPos;
                const auto i1 = (i0 + 1) % size;
                const auto frac = (float) (readPos - i0);
                lines[k] = buffer[(size_t) i0] + (buffer[(size_t) i1] - buffer[(size_t) i0]) * frac;
            }

            writeIndex = (writeIndex + 1) % size;

            const float wetL = lines[0] + 0.7f * lines[1];
            const float wetR = lines[2] + 0.7f * lines[1];
            bbdL = Dsp::flushTiny (bbdL + bbdCoeff * (wetL - bbdL));
            bbdR = Dsp::flushTiny (bbdR + bbdCoeff * (wetR - bbdR));

            const float a = std::clamp (amount, 0.0f, 1.0f);
            // Wet lines sum to ~1.7x: scale so a full ensemble keeps roughly the dry loudness.
            left  = in * (1.0f - a) + bbdL * 0.6f * a;
            right = in * (1.0f - a) + bbdR * 0.6f * a;
        }

    private:
        double sampleRate = 44100.0;
        std::vector<float> buffer;
        int writeIndex = 0;
        double slowPhase = 0.0, fastPhase = 0.0;
        float bbdCoeff = 0.5f, bbdL = 0.0f, bbdR = 0.0f;
    };
}
