#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include "dsp/combo/ComboSynth.h"
#include <cmath>

using namespace CrazyDiamondMachine;
using namespace CrazyDiamondMachine::Combo;

namespace
{
    constexpr int blockSize = 512;

    struct Stats
    {
        bool finite = true;
        float peak = 0.0f;
        double energy = 0.0, sideEnergy = 0.0;
        long samples = 0;
        double rms() const { return samples > 0 ? std::sqrt (energy / (double) samples) : 0.0; }
    };

    struct Rig
    {
        ComboSynth synth;
        Params params;
        juce::AudioBuffer<float> buffer { 2, blockSize };
        juce::MidiBuffer midi;
        double sampleRate;
        std::vector<float> capture;
        bool capturing = false;

        explicit Rig (double sr, Model model) : sampleRate (sr)
        {
            params.model = (float) model;
            synth.prepare (sr, blockSize);
        }

        void noteOn (int note) { midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0); }
        void noteOff (int note) { midi.addEvent (juce::MidiMessage::noteOff (1, note), 0); }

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

                for (int i = 0; i < blockSize; ++i)
                {
                    const float l = buffer.getSample (0, i), r = buffer.getSample (1, i);
                    stats.finite = stats.finite && std::isfinite (l) && std::isfinite (r);
                    stats.peak = std::max ({ stats.peak, std::abs (l), std::abs (r) });
                    stats.energy += 0.5 * ((double) l * l + (double) r * r);
                    stats.sideEnergy += (double) (l - r) * (l - r);
                    ++stats.samples;
                    if (capturing)
                        capture.push_back (l);
                }
            }
            return stats;
        }
    };

    double measureFrequency (const std::vector<float>& x, double sampleRate, size_t begin = 0, size_t end = 0)
    {
        end = end == 0 ? x.size() : std::min (end, x.size());
        double first = -1.0, last = -1.0;
        int crossings = 0;
        for (size_t i = std::max<size_t> (begin, 1); i < end; ++i)
            if (x[i - 1] < 0.0f && x[i] >= 0.0f)
            {
                const double t = (double) (i - 1) + x[i - 1] / (double) (x[i - 1] - x[i]);
                if (first < 0.0)
                    first = t;
                last = t;
                ++crossings;
            }
        return crossings > 1 ? (crossings - 1) * sampleRate / (last - first) : 0.0;
    }

    double pitchOf (Rig& rig, int note)
    {
        rig.noteOn (note);
        rig.run (0.1);
        rig.capturing = true;
        rig.run (1.0);
        return measureFrequency (rig.capture, rig.sampleRate);
    }

    bool isNear (double value, double expected, double tolerance) { return std::abs (value / expected - 1.0) < tolerance; }
}

//==============================================================================
TEST_CASE ("Combo Keys: every model is bounded, audible and releases at every sample rate", "[combo]")
{
    const double sampleRate = GENERATE (44100.0, 48000.0, 96000.0, 192000.0);

    for (auto model : { Model::Lowrey, Model::Solina, Model::Combo })
    {
        INFO ("sample rate " << sampleRate << ", model " << (int) model);
        Rig rig (sampleRate, model);
        rig.params.lwFlute = 1.0f; // every LOWREY stop on together
        rig.params.solBass = 1.0f;
        rig.params.drawbars.fill (8.0f);
        rig.params.cmDrive = 1.0f;

        const int chord[] = { 24, 36, 48, 55, 60, 64, 67, 72, 79, 84, 96, 108, 120, 127 };
        for (int note : chord)
            rig.noteOn (note);

        const auto held = rig.run (1.5);
        CHECK (held.finite);
        CHECK (held.peak <= 2.0f);
        CHECK (held.rms() > 1.0e-3);

        for (int note : chord)
            rig.noteOff (note);

        const auto released = rig.run (8.0);
        CHECK (released.finite);
        CHECK (rig.synth.getNumActiveVoices() == 0);
    }
}

TEST_CASE ("Combo Keys: LOWREY divide-down pitch is exact, and the vibrato moves it", "[combo]")
{
    auto lowreyFlute = [] (float vibrato)
    {
        Rig rig (48000.0, Model::Lowrey);
        rig.params.lwFlute = 1.0f;
        rig.params.lwHarpsichord = rig.params.lwVibraharp = rig.params.lwGuitar = rig.params.lwMusicBox = 0.0f;
        rig.params.lwBrilliance = 0.0f;
        rig.params.lwVibratoDepth = vibrato;
        return rig;
    };

    {
        auto rig = lowreyFlute (0.0f);
        CHECK (isNear (pitchOf (rig, 69), 440.0, 0.002));
    }
    {
        auto rig = lowreyFlute (0.0f);
        CHECK (isNear (pitchOf (rig, 45), 110.0, 0.002));
    }

    auto spread = [&] (float vibrato)
    {
        auto rig = lowreyFlute (vibrato);
        pitchOf (rig, 69);
        double lo = 1.0e9, hi = 0.0;
        const auto window = (size_t) (0.03 * rig.sampleRate);
        for (size_t start = 0; start + window <= rig.capture.size(); start += window)
        {
            const double f = measureFrequency (rig.capture, rig.sampleRate, start, start + window);
            lo = std::min (lo, f);
            hi = std::max (hi, f);
        }
        return hi / lo;
    };

    CHECK (spread (0.0f) < 1.002);
    CHECK (spread (1.0f) > 1.03); // +-50 cents: the strong organ vibrato
}

TEST_CASE ("Combo Keys: LOWREY percussive stops decay while the key is held", "[combo]")
{
    Rig rig (44100.0, Model::Lowrey);
    rig.params.lwFlute = rig.params.lwVibraharp = rig.params.lwGuitar = rig.params.lwMusicBox = 0.0f;
    rig.params.lwHarpsichord = 1.0f;
    rig.noteOn (60);
    const auto start = rig.run (0.3);
    rig.run (2.7);
    const auto later = rig.run (0.3);
    CHECK (start.rms() > 10.0 * later.rms());
}

TEST_CASE ("Combo Keys: SOLINA crescendo, ensemble stereo and bass split", "[combo]")
{
    {
        Rig rig (44100.0, Model::Solina);
        rig.params.solCrescendo = 1.0f;
        rig.noteOn (60);
        const auto attack = rig.run (0.1);
        rig.run (1.4);
        const auto sustained = rig.run (0.5);
        CHECK (attack.rms() < 0.3 * sustained.rms());
    }

    auto stereo = [] (float ensembleAmount)
    {
        Rig rig (48000.0, Model::Solina);
        rig.params.solEnsemble = ensembleAmount;
        rig.noteOn (60);
        rig.noteOn (64);
        rig.run (0.6);
        return rig.run (1.0);
    };

    const auto wide = stereo (1.0f);
    CHECK (wide.sideEnergy > 0.05 * wide.energy);
    const auto dry = stereo (0.0f);
    CHECK (dry.sideEnergy == 0.0);

    auto bassOnly = [] (int note)
    {
        Rig rig (44100.0, Model::Solina);
        rig.params.solViolin = rig.params.solViola = rig.params.solCello = 0.0f;
        rig.params.solBass = 1.0f;
        rig.noteOn (note);
        rig.run (0.6);
        return rig.run (0.5).peak;
    };

    CHECK (bassOnly (60) < 1.0e-6f);  // upper keys have no bass section
    CHECK (bassOnly (36) > 1.0e-3f);
}

TEST_CASE ("Combo Keys: COMBO drawbars sound at their footage", "[combo]")
{
    auto drawbarPitch = [] (int drawbar)
    {
        Rig rig (44100.0, Model::Combo);
        rig.params.drawbars.fill (0.0f);
        rig.params.drawbars[(size_t) drawbar] = 8.0f;
        rig.params.percOn = 0.0f;
        rig.params.keyClick = 0.0f;
        return pitchOf (rig, 69);
    };

    CHECK (isNear (drawbarPitch (2), 440.0, 0.002)); // 8'
    CHECK (isNear (drawbarPitch (0), 220.0, 0.002)); // 16'
    CHECK (isNear (drawbarPitch (3), 880.0, 0.002)); // 4'
    CHECK (isNear (drawbarPitch (4), 1320.0, 0.002)); // 2 2/3'
}

TEST_CASE ("Combo Keys: COMBO percussion is single-trigger", "[combo]")
{
    Rig rig (44100.0, Model::Combo);
    rig.params.drawbars.fill (0.0f); // percussion is the only sound
    rig.params.keyClick = 0.0f;

    rig.noteOn (60);
    CHECK (rig.run (0.1).rms() > 1.0e-3);
    rig.run (2.0);                              // percussion decays away

    rig.noteOn (64);                            // legato: no new percussion
    CHECK (rig.run (0.2).rms() < 1.0e-5);

    rig.noteOff (60);
    rig.noteOff (64);
    rig.run (0.3);
    rig.noteOn (67);                            // detached: percussion again
    CHECK (rig.run (0.1).rms() > 1.0e-3);
}

TEST_CASE ("Combo Keys: voice stealing keeps polyphony bounded", "[combo]")
{
    Rig rig (44100.0, Model::Combo);
    for (int note = 20; note < 90; ++note)
        rig.noteOn (note);

    const auto stats = rig.run (0.5);
    CHECK (stats.finite);
    CHECK (rig.synth.getNumActiveVoices() == ComboSynth::maxVoices);
}
