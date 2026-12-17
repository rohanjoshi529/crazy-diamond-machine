#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include "dsp/fx/FxChain.h"
#include <cmath>
#include <vector>

using namespace CrazyDiamondMachine;
using namespace CrazyDiamondMachine::Fx;

namespace
{
    constexpr int blockSize = 512;
    constexpr double pi = 3.14159265358979323846;

    /** Sets the bypass field for one effect (0 = on). */
    float& bypassOf (Params& p, FxChain::Effect e)
    {
        switch (e)
        {
            case FxChain::Phaser: return p.phaserBypass;
            case FxChain::Rotary: return p.rotaryBypass;
            case FxChain::Chorus: return p.chorusBypass;
            case FxChain::Echo:   return p.echoBypass;
            case FxChain::Spring: return p.springBypass;
            case FxChain::Hall:   return p.hallBypass;
            case FxChain::Gated:
            default:              return p.gatedBypass;
        }
    }

    /** Runs a stereo sine through the chain; returns the left output. */
    struct SineRig
    {
        FxChain chain;
        double sampleRate;
        double phase = 0.0, freq = 110.0;
        float amplitude = 0.5f;
        std::vector<float> l, r, input;

        explicit SineRig (double sr) : sampleRate (sr) { chain.prepare (sr, blockSize); }

        void run (int numSamples, std::vector<float>& out)
        {
            int done = 0;
            while (done < numSamples)
            {
                const int n = std::min (blockSize, numSamples - done);
                l.resize ((size_t) n);
                r.resize ((size_t) n);
                for (int i = 0; i < n; ++i)
                {
                    const float x = amplitude * (float) std::sin (2.0 * pi * phase);
                    phase += freq / sampleRate;
                    l[(size_t) i] = r[(size_t) i] = x;
                    input.push_back (x);
                }
                chain.process (l.data(), r.data(), n);
                out.insert (out.end(), l.begin(), l.end());
                done += n;
            }
        }
    };

    float maxDelta (const std::vector<float>& x, size_t from, size_t to)
    {
        float m = 0.0f;
        for (size_t i = std::max<size_t> (from, 1); i < std::min (to, x.size()); ++i)
            m = std::max (m, std::abs (x[i] - x[i - 1]));
        return m;
    }
}

TEST_CASE ("FX chain: everything bypassed is an exact pass-through", "[fx]")
{
    FxChain chain;
    chain.prepare (48000.0, blockSize);
    chain.setParams (Params {}); // defaults: all bypassed

    std::vector<float> l (blockSize), r (blockSize), refL (blockSize), refR (blockSize);
    unsigned seed = 1;
    for (int block = 0; block < 40; ++block)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            seed = seed * 1664525u + 1013904223u;
            l[(size_t) i] = refL[(size_t) i] = ((float) (seed >> 8) / 16777216.0f) * 2.0f - 1.0f;
            r[(size_t) i] = refR[(size_t) i] = 0.25f * l[(size_t) i];
        }
        chain.process (l.data(), r.data(), blockSize);
        REQUIRE (l == refL);
        REQUIRE (r == refR);
    }
}

TEST_CASE ("FX chain: every effect stays finite and bounded at every sample rate", "[fx]")
{
    const double sampleRate = GENERATE (44100.0, 48000.0, 96000.0, 192000.0);
    const int effect = GENERATE (0, 1, 2, 3, 4, 5, 6, -1); // -1 = all at once

    FxChain chain;
    chain.prepare (sampleRate, blockSize);

    Params p;
    for (int e = 0; e < FxChain::numEffects; ++e)
        bypassOf (p, (FxChain::Effect) e) = (effect < 0 || effect == e) ? 0.0f : 1.0f;

    // Push the regenerating controls hard.
    p.phaserMix = p.rotaryMix = p.chorusMix = p.echoMix = p.springMix = p.hallMix = p.gatedMix = 1.0f;
    p.phaserFeedback = 1.0f;
    p.phaserRate = 8.0f;
    p.rotaryFast = 1.0f;
    p.rotaryDrive = 1.0f;
    p.echoSwell = 1.0f;
    p.echoHeads = 11.0f;
    p.echoTone = 1.0f;
    p.echoTime = 0.03f;
    p.springDecay = 1.0f;
    p.hallDecay = 15.0f;
    p.hallSize = 1.0f;
    p.hallDamping = 0.0f;
    p.gatedThreshold = -60.0f;
    chain.setParams (p);
    chain.setTempo (140.0);

    std::vector<float> l (blockSize), r (blockSize);
    unsigned seed = 7;
    float peak = 0.0f;
    bool finite = true;
    const int blocks = (int) (3.0 * sampleRate / blockSize);

    for (int block = 0; block < blocks; ++block)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            seed = seed * 1664525u + 1013904223u;
            l[(size_t) i] = ((float) (seed >> 8) / 16777216.0f) * 2.0f - 1.0f;
            r[(size_t) i] = -l[(size_t) i];
        }
        chain.process (l.data(), r.data(), blockSize);
        for (int i = 0; i < blockSize; ++i)
        {
            finite = finite && std::isfinite (l[(size_t) i]) && std::isfinite (r[(size_t) i]);
            peak = std::max ({ peak, std::abs (l[(size_t) i]), std::abs (r[(size_t) i]) });
        }
    }

    INFO ("effect " << effect << " at " << sampleRate << " Hz, peak " << peak);
    REQUIRE (finite);
    REQUIRE (peak < 8.0f);
}

TEST_CASE ("FX chain: bypassing a running effect does not click", "[fx]")
{
    const int effect = GENERATE (0, 1, 2, 3, 4, 5, 6);
    SineRig rig (44100.0);

    Params p;
    bypassOf (p, (FxChain::Effect) effect) = 0.0f;
    rig.chain.setParams (p);

    std::vector<float> out;
    rig.run (44100, out); // 1 s with the effect running
    const size_t toggle = out.size();

    bypassOf (p, (FxChain::Effect) effect) = 1.0f;
    rig.chain.setParams (p);
    rig.run (44100 / 2, out);

    const float before = maxDelta (out, toggle - 22050, toggle);       // the effect's own signal
    const float dry = (float) (2.0 * pi * rig.freq / rig.sampleRate) * rig.amplitude;
    const float across = maxDelta (out, toggle, toggle + 4410);        // the fade-out

    INFO ("effect " << effect << ": before " << before << ", dry " << dry << ", across " << across);
    REQUIRE (across <= std::max (before, dry) * 1.1f + 0.01f);

    // Fully faded: the output is the input again, exactly.
    for (size_t i = out.size() - 100; i < out.size(); ++i)
        REQUIRE (out[i] == rig.input[i]);
}

TEST_CASE ("FX chain: switching an effect in fades it in without a click", "[fx]")
{
    // Effects whose wet signal starts from the input (no empty delay line to fill first).
    const int effect = GENERATE (0, 5, 6);
    SineRig rig (44100.0);
    rig.chain.setParams (Params {});

    std::vector<float> out;
    rig.run (22050, out);
    const size_t toggle = out.size();

    Params p;
    bypassOf (p, (FxChain::Effect) effect) = 0.0f;
    rig.chain.setParams (p);
    rig.run (88200, out);

    const float steady = maxDelta (out, out.size() - 22050, out.size());
    const float dry = (float) (2.0 * pi * rig.freq / rig.sampleRate) * rig.amplitude;
    const float across = maxDelta (out, toggle, toggle + 2205);

    INFO ("effect " << effect << ": steady " << steady << ", across " << across);
    REQUIRE (across <= std::max (steady, dry) * 1.1f + 0.01f);
}

TEST_CASE ("FX chain: echo sync follows the tempo", "[fx]")
{
    FxChain chain;
    chain.prepare (48000.0, blockSize);

    Params p;
    p.echoBypass = 0.0f;
    p.echoMix = 1.0f;
    p.echoHeads = 0.0f;  // head 1 only
    p.echoSync = 4.0f;   // 1/4 note
    p.echoSwell = 0.0f;
    p.echoWow = 0.0f;
    chain.setParams (p);
    chain.setTempo (120.0); // 1/4 note = 0.5 s = 24000 samples

    std::vector<float> l (blockSize, 0.0f), r (blockSize, 0.0f), out;
    l[0] = r[0] = 0.5f;
    for (int block = 0; block < 100; ++block)
    {
        chain.process (l.data(), r.data(), blockSize);
        out.insert (out.end(), l.begin(), l.end());
        std::fill (l.begin(), l.end(), 0.0f);
        std::fill (r.begin(), r.end(), 0.0f);
    }

    // The mix is fully wet after the 20 ms fade; find the echo of the impulse.
    size_t peakIndex = 2000;
    for (size_t i = 2000; i < out.size(); ++i)
        if (std::abs (out[i]) > std::abs (out[peakIndex]))
            peakIndex = i;

    INFO ("echo peak at sample " << peakIndex);
    REQUIRE (std::abs ((double) peakIndex - 24000.0) < 8.0);
}

TEST_CASE ("Multi-head echo: each selected head repeats at its own spacing", "[fx]")
{
    MultiHeadEcho echo;
    echo.prepare (44100.0);
    echo.update (4, 0.1, 0.0f, 0.0f, 0.0f); // heads 1+2, no feedback, no wow

    std::vector<float> out;
    for (int i = 0; i < 44100; ++i)
    {
        float l = 0.0f, r = 0.0f;
        echo.process (i == 0 ? 0.5f : 0.0f, i == 0 ? 0.5f : 0.0f, l, r);
        out.push_back (l + r);
    }

    auto peakNear = [&out] (size_t centre)
    {
        float m = 0.0f;
        for (size_t i = centre - 2; i <= centre + 2; ++i)
            m = std::max (m, std::abs (out[i]));
        return m;
    };

    REQUIRE (peakNear (4410) > 0.1f);
    REQUIRE (peakNear (8820) > 0.1f);
    REQUIRE (peakNear (13230) < 1.0e-3f); // head 3 not selected
    REQUIRE (std::abs (out[2000]) < 1.0e-6f);
}

TEST_CASE ("Gated reverb: the 80s gate chops the tail a plain hall keeps", "[fx]")
{
    const double sampleRate = 48000.0;
    HallReverb hall;
    GatedReverb gated;
    hall.prepare (sampleRate);
    gated.prepare (sampleRate);
    hall.set (0.2f + 0.6f * 0.6f, 4.0f, 0.25f, 0.0f);
    gated.update (0.6f, 0.25f, 0.03f, -30.0f);

    double hallTail = 0.0, gatedTail = 0.0, gatedBody = 0.0;
    unsigned seed = 3;
    for (int i = 0; i < (int) (1.5 * sampleRate); ++i)
    {
        float x = 0.0f;
        if (i < (int) (0.02 * sampleRate)) // a 20 ms snare-like burst
        {
            seed = seed * 1664525u + 1013904223u;
            x = ((float) (seed >> 8) / 16777216.0f) * 2.0f - 1.0f;
        }

        float hl = 0.0f, hr = 0.0f, gl = 0.0f, gr = 0.0f;
        hall.process (x, x, hl, hr);
        gated.process (x, x, gl, gr);

        const double t = i / sampleRate;
        if (t > 0.6 && t < 1.2)
        {
            hallTail += hl * hl + hr * hr;
            gatedTail += gl * gl + gr * gr;
        }
        if (t > 0.05 && t < 0.2)
            gatedBody += gl * gl + gr * gr;
    }

    INFO ("hall tail " << hallTail << ", gated tail " << gatedTail << ", gated body " << gatedBody);
    REQUIRE (gatedBody > 1.0e-3);              // the gated room is big while open
    REQUIRE (gatedTail < 0.01 * hallTail);     // and then it's gone
}

TEST_CASE ("Rotary: the rotors speed up and slow down with inertia", "[fx]")
{
    Rotary rotary;
    rotary.prepare (44100.0);

    for (int i = 0; i < 20; ++i)
        rotary.update (blockSize, false, 0.2f, 0.5f, 0.8f);
    REQUIRE (rotary.getHornRate() < 1.0);

    rotary.update (blockSize, true, 0.2f, 0.5f, 0.8f);
    const double justSwitched = rotary.getHornRate();
    REQUIRE (justSwitched < 2.0); // no instant jump: the horn has mass

    for (int i = 0; i < (int) (5.0 * 44100.0 / blockSize); ++i)
        rotary.update (blockSize, true, 0.2f, 0.5f, 0.8f);
    REQUIRE (rotary.getHornRate() > 6.0);

    for (int i = 0; i < (int) (8.0 * 44100.0 / blockSize); ++i)
        rotary.update (blockSize, false, 0.2f, 0.5f, 0.8f);
    REQUIRE (rotary.getHornRate() < 1.5);
}
