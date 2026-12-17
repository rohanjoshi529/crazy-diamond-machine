#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include "dsp/rhythm/RhythmSynth.h"
#include <cmath>
#include <cstring>
#include <vector>

using namespace CrazyDiamondMachine;
using namespace CrazyDiamondMachine::Rhythm;

namespace
{
    constexpr int blockSize = 512;

    struct Rig
    {
        RhythmSynth synth;
        Params params;
        Transport transport;
        juce::AudioBuffer<float> buffer { 2, blockSize };
        juce::MidiBuffer midi;
        double sampleRate;
        std::vector<float> out; // left + right per sample

        explicit Rig (double sr = 44100.0) : sampleRate (sr) { synth.prepare (sr, blockSize); }

        /** Renders numSamples; MIDI notes in `notes` are sent at the start. */
        void run (int numSamples, std::vector<int> notes = {})
        {
            int done = 0;
            while (done < numSamples)
            {
                const int n = std::min (blockSize, numSamples - done);
                midi.clear();
                if (done == 0)
                    for (int note : notes)
                        midi.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) 120), 0);

                buffer.clear();
                synth.setParams (params);
                synth.setTransport (transport);
                synth.render (buffer, midi, n);
                for (int i = 0; i < n; ++i)
                    out.push_back (buffer.getSample (0, i) + buffer.getSample (1, i));

                if (transport.isPlaying)
                    transport.ppqPosition += n / sampleRate * transport.bpm / 60.0;
                done += n;
            }
        }

        double rms (double from, double to) const
        {
            const auto a = (size_t) (from * sampleRate), b = std::min (out.size(), (size_t) (to * sampleRate));
            double e = 0.0;
            for (size_t i = a; i < b; ++i)
                e += (double) out[i] * out[i];
            return b > a ? std::sqrt (e / (double) (b - a)) : 0.0;
        }

        size_t firstNonSilent (size_t from = 0) const
        {
            for (size_t i = from; i < out.size(); ++i)
                if (std::abs (out[i]) > 1.0e-6f)
                    return i;
            return out.size();
        }
    };

    int hitsInRow (int pattern, int voice)
    {
        int hits = 0;
        for (int s = 0; s < numSteps; ++s)
            hits += presetStepVelocity (pattern, voice, s) > 0.0f ? 1 : 0;
        return hits;
    }
}

TEST_CASE ("Rhythm Box: every preset row is exactly 16 steps", "[rhythm]")
{
    for (int pattern = 0; pattern < 5; ++pattern)
        for (int v = 0; v < numVoices; ++v)
        {
            INFO ("pattern " << pattern << " voice " << v);
            REQUIRE (std::strlen (getPresetPattern (pattern).rows[(size_t) v]) == (size_t) numSteps);
        }
}

TEST_CASE ("Rhythm Box: every voice sounds from its MIDI note and then dies away", "[rhythm]")
{
    const int note = GENERATE (36, 38, 37, 42, 56, 63, 54, 73);
    const double sampleRate = GENERATE (44100.0, 96000.0);

    Rig rig (sampleRate);
    rig.run ((int) (2.0 * sampleRate), { note });

    bool finite = true;
    float peak = 0.0f;
    for (float x : rig.out)
    {
        finite = finite && std::isfinite (x);
        peak = std::max (peak, std::abs (x));
    }

    const double body = rig.rms (0.0, 0.1), tail = rig.rms (1.5, 2.0);
    INFO ("note " << note << " at " << sampleRate << ": peak " << peak << ", body " << body << ", tail " << tail);
    REQUIRE (RhythmSynth::voiceForNote (note) >= 0);
    REQUIRE (finite);
    REQUIRE (peak > 0.02f);
    REQUIRE (peak < 4.0f);
    REQUIRE (tail < 0.01 * body);
}

TEST_CASE ("Rhythm Box: notes outside the kit map are ignored", "[rhythm]")
{
    Rig rig;
    rig.run (4410, { 60, 20, 100 });
    REQUIRE (rig.rms (0.0, 0.1) == 0.0);
}

TEST_CASE ("Rhythm Box: Free mode plays sixteenths at the set tempo", "[rhythm]")
{
    const float swing = GENERATE (0.0f, 0.5f);
    Rig rig;
    rig.params.playMode = (float) PlayMode::Free;
    rig.params.pattern = (float) MamaPattern;
    rig.params.tempo = 120.0f;
    rig.params.swing = swing;

    rig.run (88200); // 2 s at 120 bpm = 4 beats = 16 sixteenths
    REQUIRE (rig.synth.getStepsFired() == 16);

    // One bar of the Mama-style pattern, hit for hit.
    for (int v = 0; v < numVoices; ++v)
    {
        INFO ("voice " << v);
        REQUIRE (rig.synth.getTriggerCount (v) == hitsInRow (MamaPattern, v));
    }
}

TEST_CASE ("Rhythm Box: an empty User pattern runs silently", "[rhythm]")
{
    Rig rig;
    rig.params.playMode = (float) PlayMode::Free;
    rig.params.pattern = (float) UserPattern;
    rig.run (44100);
    REQUIRE (rig.synth.getStepsFired() > 0);
    REQUIRE (rig.rms (0.0, 1.0) == 0.0);
}

TEST_CASE ("Rhythm Box: User pattern steps land on time, and swing delays the off-beats", "[rhythm]")
{
    const float swing = GENERATE (0.0f, 0.75f);
    Rig rig;
    rig.params.playMode = (float) PlayMode::Free;
    rig.params.pattern = (float) UserPattern;
    rig.params.tempo = 120.0f;
    rig.params.swing = swing;
    rig.params.user[HiHat][1] = 1.0f; // the second sixteenth: an off-beat

    rig.run (22050);

    const double stepSamples = 44100.0 * 60.0 / 120.0 / 4.0; // 5512.5
    const double expected = stepSamples * (1.0 + 0.5 * swing);
    const auto first = (double) rig.firstNonSilent();
    INFO ("first hit at " << first << ", expected " << expected);
    REQUIRE (std::abs (first - expected) < 3.0);
}

TEST_CASE ("Rhythm Box: Host Sync follows the song position", "[rhythm]")
{
    SECTION ("on a step boundary the step fires at once")
    {
        Rig rig;
        rig.params.playMode = (float) PlayMode::HostSync;
        rig.params.pattern = (float) MamaPattern;
        rig.transport = { 120.0, true, true, 1.0 }; // beat 2 = step 4 (Mama: snare)
        rig.run (blockSize);
        REQUIRE (rig.synth.getStepsFired() == 1);
        REQUIRE (rig.synth.getTriggerCount (Snare) == 1);
    }

    SECTION ("between steps it waits for the next one")
    {
        Rig rig;
        rig.params.playMode = (float) PlayMode::HostSync;
        rig.params.pattern = (float) MamaPattern;
        rig.transport = { 120.0, true, true, 1.1 };
        rig.run (blockSize);
        REQUIRE (rig.synth.getStepsFired() == 0);
        rig.run (44100); // 1 s more at 120 bpm: 8 steps
        REQUIRE (rig.synth.getStepsFired() == 8);
    }

    SECTION ("a stopped host plays nothing")
    {
        Rig rig;
        rig.params.playMode = (float) PlayMode::HostSync;
        rig.params.pattern = (float) MamaPattern;
        rig.transport = { 120.0, false, true, 0.0 };
        rig.run (44100);
        REQUIRE (rig.synth.getStepsFired() == 0);
        REQUIRE (rig.rms (0.0, 1.0) == 0.0);
    }

    SECTION ("a jump in song position resyncs the pattern")
    {
        Rig rig;
        rig.params.playMode = (float) PlayMode::HostSync;
        rig.params.pattern = (float) MamaPattern;
        rig.transport = { 120.0, true, true, 0.0 };
        rig.run (44100);
        const int before = rig.synth.getStepsFired();
        rig.transport.ppqPosition = 0.0; // loop back to the start
        rig.run (blockSize);
        REQUIRE (rig.synth.getStepsFired() == before + 1);
    }
}

TEST_CASE ("Rhythm Box: the Mama-style setup is loud, gated and echoing, and stays bounded", "[rhythm]")
{
    const double sampleRate = GENERATE (44100.0, 48000.0, 96000.0, 192000.0);

    Params p;
    applyMamaSetup (p);
    REQUIRE ((int) p.pattern == MamaPattern);
    REQUIRE (p.gatedSend > 0.5f);
    REQUIRE (p.echoSend > 0.0f);
    REQUIRE ((int) p.playMode == (int) PlayMode::Free); // Off becomes Free

    Rig rig (sampleRate);
    rig.params = p;
    rig.params.playMode = (float) PlayMode::Free;
    rig.run ((int) (4.0 * sampleRate));

    bool finite = true;
    float peak = 0.0f;
    for (float x : rig.out)
    {
        finite = finite && std::isfinite (x);
        peak = std::max (peak, std::abs (x));
    }
    INFO ("peak " << peak);
    REQUIRE (finite);
    REQUIRE (peak > 0.1f);
    REQUIRE (peak <= 4.0f); // two soft-clipped channels summed
}

TEST_CASE ("Rhythm Box: the gated-reverb send adds a big room only around the hits", "[rhythm]")
{
    Rig dry, gated;
    gated.params.gatedSend = 1.0f;
    gated.params.gatedHold = 0.2f;
    gated.params.gatedRelease = 0.02f;

    dry.run (44100, { 38 });
    gated.run (44100, { 38 });

    // While open, the gated version is much bigger than the dry snare.
    REQUIRE (gated.rms (0.1, 0.2) > 2.0 * dry.rms (0.1, 0.2));
    // After hold + release the room is shut.
    REQUIRE (gated.rms (0.5, 1.0) < 1.0e-3);
}
