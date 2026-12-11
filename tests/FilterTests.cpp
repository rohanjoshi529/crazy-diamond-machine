#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/analog/LadderFilter.h"
#include "dsp/analog/Modulators.h"
#include <cmath>

using namespace CrazyDiamondMachine::Analog;

namespace
{
    const char* typeName (FilterType t)
    {
        switch (t)
        {
            case FilterType::Moog: return "MINI ladder";
            case FilterType::Arp:  return "ARP 4072";
            case FilterType::Cem:  return "PROPHET CEM";
        }
        return "?";
    }
}

TEST_CASE ("Filters stay finite and bounded at maximum resonance", "[filter]")
{
    juce::ScopedNoDenormals noDenormals;

    const auto type = GENERATE (FilterType::Moog, FilterType::Arp, FilterType::Cem);
    const double sr = GENERATE (44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0);
    const float drive = GENERATE (0.0f, 1.0f);

    for (const double cutoff : { 20.0, 200.0, 2000.0, 10000.0, 20000.0, sr }) // sr: beyond Nyquist, must clamp
    {
        INFO (typeName (type) << " @ " << sr << " Hz, cutoff " << cutoff << ", drive " << drive);

        LadderFilter f;
        f.setSampleRate (sr);
        f.setType (type);
        f.setResonance (1.0f);
        f.setDrive (drive);
        f.setCutoff ((float) cutoff);

        Rng rng (42);
        const int n = (int) sr;
        bool finite = true;
        float peak = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            // Hot noise for half a second, then a single impulse, then silence.
            const float x = i < n / 2 ? 2.0f * rng.bipolar() : (i == n / 2 ? 1.0f : 0.0f);
            const float y = f.process (x);
            finite = finite && std::isfinite (y);
            peak = std::max (peak, std::abs (y));
        }

        REQUIRE (finite);
        REQUIRE (peak < 20.0f); // bounded: no runaway
    }
}

TEST_CASE ("Filters survive fast cutoff sweeps at maximum resonance", "[filter]")
{
    juce::ScopedNoDenormals noDenormals;

    const auto type = GENERATE (FilterType::Moog, FilterType::Arp, FilterType::Cem);
    const double sr = GENERATE (44100.0, 96000.0, 192000.0);
    INFO (typeName (type) << " @ " << sr << " Hz");

    LadderFilter f;
    f.setSampleRate (sr);
    f.setType (type);
    f.setResonance (1.0f);
    f.setDrive (1.0f);

    Rng rng (7);
    bool finite = true;
    float peak = 0.0f;
    const int n = (int) sr;

    for (int i = 0; i < n; ++i)
    {
        // Sweep 20 Hz .. 20 kHz and back, 20 times a second.
        const double t = std::fmod (i * 20.0 / sr, 1.0);
        const double tri = t < 0.5 ? t * 2.0 : 2.0 - t * 2.0;
        f.setCutoff ((float) (20.0 * std::pow (1000.0, tri)));

        const float y = f.process (4.0f * rng.bipolar());
        finite = finite && std::isfinite (y);
        peak = std::max (peak, std::abs (y));
    }

    REQUIRE (finite);
    REQUIRE (peak < 20.0f); // bounded: no runaway
}

TEST_CASE ("Filters self-oscillate at maximum resonance", "[filter]")
{
    juce::ScopedNoDenormals noDenormals;

    const auto type = GENERATE (FilterType::Moog, FilterType::Arp, FilterType::Cem);
    const double sr = GENERATE (44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0);
    INFO (typeName (type) << " @ " << sr << " Hz");

    LadderFilter f;
    f.setSampleRate (sr);
    f.setType (type);
    f.setResonance (1.0f);
    f.setCutoff (1000.0f);

    const int n = (int) (2.0 * sr);
    const int tail = (int) (0.1 * sr);
    double energy = 0.0;

    for (int i = 0; i < n; ++i)
    {
        const float y = f.process (i == 0 ? 0.01f : 0.0f);
        REQUIRE (std::isfinite (y));
        if (i >= n - tail)
            energy += (double) y * y;
    }

    const double rms = std::sqrt (energy / tail);
    REQUIRE (rms > 0.01);
}

TEST_CASE ("Filters ring down to silence below self-oscillation", "[filter]")
{
    juce::ScopedNoDenormals noDenormals;

    const auto type = GENERATE (FilterType::Moog, FilterType::Arp, FilterType::Cem);
    const double sr = GENERATE (44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0);

    for (const float cutoff : { 200.0f, 2000.0f, 10000.0f })
    {
        INFO (typeName (type) << " @ " << sr << " Hz, cutoff " << cutoff);

        LadderFilter f;
        f.setSampleRate (sr);
        f.setType (type);
        f.setResonance (0.85f); // loop gain clearly below 4 for every model
        f.setCutoff (cutoff);

        Rng rng (3);
        for (int i = 0; i < (int) (0.2 * sr); ++i)
            f.process (rng.bipolar());

        float tailPeak = 0.0f;
        const int n = (int) (2.0 * sr);
        for (int i = 0; i < n; ++i)
        {
            const float y = f.process (0.0f);
            if (i >= n - (int) (0.1 * sr))
                tailPeak = std::max (tailPeak, std::abs (y));
        }

        REQUIRE (tailPeak < 1.0e-3f);
    }
}
