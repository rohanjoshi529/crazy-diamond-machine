#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include "dsp/analog/BlepOscillator.h"
#include <cmath>

using namespace CrazyDiamondMachine::Analog;

TEST_CASE ("PolyBLEP oscillators are bounded with no DC on saw", "[osc]")
{
    const double sr = GENERATE (44100.0, 192000.0);
    const auto wave = GENERATE (Wave::Saw, Wave::Pulse, Wave::Triangle);

    for (const double hz : { 55.0, 440.0, 3520.0, 8000.0 })
    {
        INFO ("wave " << (int) wave << " @ " << hz << " Hz, sr " << sr);

        BlepOscillator osc;
        const int n = (int) sr;
        double sum = 0.0;
        float peak = 0.0f;
        double wrapped = -1.0;

        for (int i = 0; i < n; ++i)
        {
            const float y = osc.process (hz / sr, wave, 0.5f, -1.0, wrapped);
            REQUIRE (std::isfinite (y));
            sum += y;
            peak = std::max (peak, std::abs (y));
        }

        REQUIRE (peak < 1.5f);
        REQUIRE (std::abs (sum / n) < 0.02);
    }
}

TEST_CASE ("Hard sync stays bounded", "[osc]")
{
    const double sr = GENERATE (44100.0, 96000.0, 192000.0);
    const auto wave = GENERATE (Wave::Saw, Wave::Pulse, Wave::Triangle);

    for (const double ratio : { 1.0, 1.37, 2.5, 7.9 })
    {
        INFO ("wave " << (int) wave << " ratio " << ratio << " sr " << sr);

        BlepOscillator master, slave;
        float peak = 0.0f;

        for (int i = 0; i < (int) sr; ++i)
        {
            double wrap = -1.0, unused = -1.0;
            master.process (220.0 / sr, Wave::Saw, 0.5f, -1.0, wrap);
            const float y = slave.process (220.0 * ratio / sr, wave, 0.3f, wrap, unused);
            REQUIRE (std::isfinite (y));
            peak = std::max (peak, std::abs (y));
        }

        REQUIRE (peak < 2.0f);
    }
}
