#pragma once

#include <cmath>

namespace CrazyDiamondMachine::Dsp
{
    /**
        Snaps values too small to hear (below 1e-15, about -300 dB) to exactly zero.

        Used on the state of recursive filters, feedback loops and decays, so a fading tail
        reaches true zero instead of crawling through the subnormal range, which is very
        slow on most CPUs. The processor also turns on flush-to-zero for each block; this
        keeps the DSP safe on its own (tests, and any code path that runs without it).
    */
    inline float flushTiny (float x) noexcept
    {
        return std::abs (x) < 1.0e-15f ? 0.0f : x;
    }
}
