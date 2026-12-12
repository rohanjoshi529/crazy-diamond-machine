#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include "dsp/guitar/GuitarSynth.h"
#include <cmath>

using namespace CrazyDiamondMachine;
using namespace CrazyDiamondMachine::Guitar;

namespace
{
    constexpr int blockSize = 512;

    struct Stats
    {
        bool finite = true;
        float peak = 0.0f;
        double energy = 0.0;
        long samples = 0;
        double rms() const { return samples > 0 ? std::sqrt (energy / (double) samples) : 0.0; }
    };

    struct Rig
    {
        GuitarSynth synth;
        Params params;
        juce::AudioBuffer<float> buffer { 2, blockSize };
        juce::MidiBuffer midi;
        double sampleRate;
        double minVibrato = 1.0e9, maxVibrato = -1.0e9;

        explicit Rig (double sr, Params p = {}) : params (p), sampleRate (sr) { synth.prepare (sr, blockSize); }

        void noteOn (int note, int velocity = 100) { midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) velocity), 0); }
        void noteOff (int note) { midi.addEvent (juce::MidiMessage::noteOff (1, note), 0); }
        void cc (int number, int value) { midi.addEvent (juce::MidiMessage::controllerEvent (1, number, value), 0); }
        void bend (int value) { midi.addEvent (juce::MidiMessage::pitchWheel (1, value), 0); }

        Stats run (double seconds)
        {
            Stats stats;
            const auto blocks = std::max (1, (int) std::lround (seconds * sampleRate / blockSize));

            for (int b = 0; b < blocks; ++b)
            {
                buffer.clear();
                synth.setParams (params);
                synth.render (buffer, midi, blockSize);
                midi.clear();

                minVibrato = std::min (minVibrato, synth.getVibratoSemitones());
                maxVibrato = std::max (maxVibrato, synth.getVibratoSemitones());

                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < blockSize; ++i)
                    {
                        const float y = buffer.getSample (ch, i);
                        stats.finite = stats.finite && std::isfinite (y);
                        stats.peak = std::max (stats.peak, std::abs (y));
                        stats.energy += (double) y * y;
                        ++stats.samples;
                    }
            }
            return stats;
        }
    };

    Params dry (Params p = {})
    {
        p.echoMix = 0.0f;
        p.reverbMix = 0.0f;
        return p;
    }

    /** Pitch by autocorrelation, searched within +-30% of the expected period. */
    double autocorrelationFrequency (const std::vector<float>& x, double sampleRate, double expectedHz)
    {
        const double expectedLag = sampleRate / expectedHz;
        const int lo = std::max (2, (int) (expectedLag * 0.7)), hi = (int) (expectedLag * 1.3) + 1;
        const int window = (int) x.size() - hi - 2;

        auto r = [&] (int lag)
        {
            double sum = 0.0;
            for (int n = 0; n < window; ++n)
                sum += (double) x[(size_t) n] * x[(size_t) (n + lag)];
            return sum;
        };

        int best = lo;
        double bestValue = -1.0e30;
        for (int lag = lo; lag <= hi; ++lag)
        {
            const double v = r (lag);
            if (v > bestValue) { bestValue = v; best = lag; }
        }

        const double a = r (best - 1), b = bestValue, c = r (best + 1);
        const double denom = a - 2.0 * b + c;
        const double offset = std::abs (denom) > 1.0e-20 ? 0.5 * (a - c) / denom : 0.0;
        return sampleRate / (best + offset);
    }

    double goertzelMagnitude (const std::vector<float>& x, double sampleRate, double hz)
    {
        const double w = 2.0 * 3.14159265358979 * hz / sampleRate;
        const double coeff = 2.0 * std::cos (w);
        double s1 = 0.0, s2 = 0.0;
        for (float v : x)
        {
            const double s = v + coeff * s1 - s2;
            s2 = s1;
            s1 = s;
        }
        return std::sqrt (s1 * s1 + s2 * s2 - coeff * s1 * s2);
    }

    std::vector<float> pluckString (double sampleRate, double hz, double sustain, float damping, float pickPosition,
                                    double skipSeconds, double seconds)
    {
        KarplusString s;
        s.prepare (sampleRate);
        s.setFrequency (hz);
        s.setDecay (sustain, damping);
        Analog::Rng rng (1234u);
        s.pluck (0.8f, 0.7f, pickPosition, rng);

        for (int i = 0; i < (int) (skipSeconds * sampleRate); ++i)
            s.process (0.0f);

        std::vector<float> out ((size_t) (seconds * sampleRate));
        for (auto& v : out)
            v = s.process (0.0f);
        return out;
    }

    double rmsOf (const std::vector<float>& x)
    {
        double e = 0.0;
        for (float v : x)
            e += (double) v * v;
        return std::sqrt (e / (double) std::max<size_t> (1, x.size()));
    }
}

//==============================================================================
TEST_CASE ("Guitar string: Karplus-Strong pitch is in tune across the range", "[guitar]")
{
    const double sampleRate = GENERATE (44100.0, 96000.0);

    for (int note : { 40, 52, 64, 76, 88 })
    {
        const double hz = 440.0 * std::exp2 ((note - 69) / 12.0);
        const auto x = pluckString (sampleRate, hz, 8.0, 0.3f, 0.2f, 0.05, 0.4);
        INFO ("sample rate " << sampleRate << ", note " << note);
        CHECK (std::abs (autocorrelationFrequency (x, sampleRate, hz) / hz - 1.0) < 0.003); // ~5 cents
    }
}

TEST_CASE ("Guitar string: Sustain sets the decay; pick position shapes the harmonics", "[guitar]")
{
    const double hz = 196.0;
    const auto longString = pluckString (48000.0, hz, 10.0, 0.2f, 0.2f, 1.0, 0.2);
    const auto shortString = pluckString (48000.0, hz, 1.0, 0.2f, 0.2f, 1.0, 0.2);
    CHECK (rmsOf (longString) > 10.0 * rmsOf (shortString));

    // Picking at the middle of the string cancels the even harmonics.
    auto secondHarmonicRatio = [&] (float pickPosition)
    {
        const auto x = pluckString (48000.0, hz, 10.0, 0.0f, pickPosition, 0.02, 0.5);
        return goertzelMagnitude (x, 48000.0, 2.0 * hz) / goertzelMagnitude (x, 48000.0, hz);
    };
    CHECK (secondHarmonicRatio (0.5f) < 0.25 * secondHarmonicRatio (0.2f));
}

TEST_CASE ("Guitar: presets and extreme settings stay bounded at every sample rate", "[guitar]")
{
    const double sampleRate = GENERATE (44100.0, 48000.0, 96000.0, 192000.0);

    Params extreme;
    extreme.driveType = 1.0f;
    extreme.drive = extreme.ampGain = extreme.master = extreme.compressor = extreme.presence = 1.0f;
    extreme.bass = extreme.middle = extreme.treble = 1.0f;
    extreme.bloom = 1.0f;
    extreme.bloomTime = 0.3f;
    extreme.echoFeedback = 0.95f;
    extreme.echoMix = extreme.echoWow = extreme.reverbMix = extreme.reverbSize = extreme.level = 1.0f;
    extreme.bendRange = 12.0f;

    const Params settings[] = { makePreset (Preset::ShineOn), makePreset (Preset::WishYouWereHere), extreme };

    for (size_t k = 0; k < 3; ++k)
    {
        INFO ("sample rate " << sampleRate << ", setting " << k);
        Rig rig (sampleRate, settings[k]);
        rig.noteOn (64, 127);
        rig.cc (1, 127);
        rig.bend (16383);
        const auto played = rig.run (3.0);
        CHECK (played.finite);
        CHECK (played.peak <= 2.0f);
        CHECK (played.rms() > 1.0e-3);

        rig.noteOn (100, 127); // high note, bent up an octave: near the interpolator's limit
        const auto high = rig.run (0.5);
        CHECK (high.finite);
        CHECK (high.peak <= 2.0f);
    }
}

TEST_CASE ("Guitar: held notes bloom into feedback", "[guitar]")
{
    auto tail = [] (float bloom)
    {
        Params p = dry();
        p.sustain = 2.0f;
        p.bloom = bloom;
        p.bloomTime = 0.5f;
        Rig rig (44100.0, p);
        rig.noteOn (59);
        rig.run (5.5);
        return rig.run (0.5).rms();
    };

    CHECK (tail (1.0f) > 4.0 * tail (0.0f));
}

TEST_CASE ("Guitar: legato slides, detached notes pick", "[guitar]")
{
    {
        Rig rig (44100.0, dry());
        rig.noteOn (60);
        rig.run (0.3);
        rig.noteOn (67);                 // overlapping: slide up, no pick
        rig.run (0.3);
        CHECK (rig.synth.getPluckCount() == 1);
        CHECK (std::abs (rig.synth.getCurrentPitch() - 67.0) < 0.05);

        rig.noteOff (67);                // pull back to the held note
        rig.run (0.3);
        CHECK (std::abs (rig.synth.getCurrentPitch() - 60.0) < 0.05);

        rig.noteOff (60);
        rig.run (0.1);
        rig.noteOn (62);                 // detached: picked
        rig.run (0.1);
        CHECK (rig.synth.getPluckCount() == 2);
    }
    {
        Params p = dry();
        p.pickMode = (float) PickMode::AlwaysPick;
        Rig rig (44100.0, p);
        rig.noteOn (60);
        rig.run (0.2);
        rig.noteOn (67);
        rig.run (0.2);
        CHECK (rig.synth.getPluckCount() == 2);
    }
}

TEST_CASE ("Guitar: pitch bend range and upward finger vibrato", "[guitar]")
{
    {
        Params p = dry();
        p.bendRange = 12.0f;
        Rig rig (44100.0, p);
        rig.noteOn (60);
        rig.bend (16383);
        rig.run (0.2);
        CHECK (std::abs (rig.synth.getCurrentPitch() - 72.0) < 0.01);
    }
    {
        Rig rig (44100.0, dry());
        rig.noteOn (60);
        rig.run (1.0);
        CHECK (rig.maxVibrato == 0.0); // no wheel, no aftertouch: no vibrato

        rig.minVibrato = 1.0e9;
        rig.maxVibrato = -1.0e9;
        rig.cc (1, 127);
        rig.run (1.0);
        CHECK (rig.minVibrato >= 0.0);  // finger vibrato only bends up
        CHECK (rig.maxVibrato > 0.35);  // default depth 45 cents
    }
}

TEST_CASE ("Guitar: releasing the key mutes the string", "[guitar]")
{
    Rig rig (44100.0, dry());
    rig.noteOn (64);
    const auto held = rig.run (1.0);
    rig.noteOff (64);
    rig.run (0.5);
    const auto after = rig.run (0.3);
    CHECK (after.rms() < 0.01 * held.rms());
}

TEST_CASE ("Guitar: tape echo repeats at the set time and decays", "[guitar]")
{
    const double sr = 48000.0;
    TapeEcho echo;
    echo.prepare (sr);
    echo.set (0.3, 0.5, 0.0, 0.0);

    std::vector<float> out ((size_t) sr);
    for (size_t i = 0; i < out.size(); ++i)
        out[i] = echo.process (i < 48 ? 0.5f : 0.0f);

    auto peakIn = [&] (double from, double to)
    {
        float peak = 0.0f;
        size_t at = 0;
        for (auto i = (size_t) (from * sr); i < (size_t) (to * sr); ++i)
            if (std::abs (out[i]) > peak) { peak = std::abs (out[i]); at = i; }
        return std::make_pair (peak, (double) at / sr);
    };

    const auto first = peakIn (0.2, 0.45);
    const auto second = peakIn (0.5, 0.75);
    CHECK (std::abs (first.second - 0.3) < 0.003);
    CHECK (second.first < first.first);
    CHECK (second.first > 0.0f);

    // Maximum feedback and wow stay bounded.
    echo.set (0.25, 0.95, 1.0, 1.0);
    float peak = 0.0f;
    for (int i = 0; i < (int) (10.0 * sr); ++i)
    {
        const float y = echo.process (i < 4800 ? 0.9f : 0.0f);
        REQUIRE (std::isfinite (y));
        peak = std::max (peak, std::abs (y));
    }
    CHECK (peak <= 1.0f);
}

TEST_CASE ("Guitar: the 4x12 cabinet filter rolls off the fizz", "[guitar]")
{
    const double sr = 48000.0;
    auto level = [&] (double hz)
    {
        Cabinet cab;
        cab.prepare (sr);
        double e = 0.0;
        for (int i = 0; i < (int) (0.3 * sr); ++i)
        {
            const float y = cab.process ((float) std::sin (2.0 * 3.14159265358979 * hz * i / sr));
            if (i > (int) (0.1 * sr))
                e += (double) y * y;
        }
        return std::sqrt (e);
    };

    CHECK (level (10000.0) < 0.15 * level (1000.0));
    CHECK (level (40.0) < 0.5 * level (1000.0));
}

TEST_CASE ("Guitar: presets", "[guitar]")
{
    const auto shine = makePreset (Preset::ShineOn);
    const auto wywh = makePreset (Preset::WishYouWereHere);
    CHECK (Params{}.echoMix == shine.echoMix);   // a fresh instance starts on Shine On
    CHECK (wywh.echoMix < shine.echoMix);        // Wish You Were Here is cleaner and drier
    CHECK (wywh.drive < shine.drive);
    CHECK (wywh.reverbMix < shine.reverbMix);
}
