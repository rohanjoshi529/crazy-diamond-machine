#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include "dsp/analog/AnalogSynth.h"
#include <cmath>

using namespace CrazyDiamondMachine::Analog;

namespace
{
    constexpr int blockSize = 512;

    struct RenderStats
    {
        bool finite = true;
        float peak = 0.0f;
        double energy = 0.0;
        long samples = 0;

        double rms() const { return samples > 0 ? std::sqrt (energy / (double) samples) : 0.0; }
    };

    void renderBlock (AnalogSynth& synth, juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, RenderStats& stats)
    {
        buffer.clear();
        synth.render (buffer, midi, blockSize);
        midi.clear();

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < blockSize; ++i)
            {
                const float y = buffer.getSample (ch, i);
                stats.finite = stats.finite && std::isfinite (y);
                stats.peak = std::max (stats.peak, std::abs (y));
                stats.energy += (double) y * y;
                ++stats.samples;
            }
    }

    /** Every control pushed hard: max resonance and drive, sync, poly-mod, age and slop. */
    Params extremeParams (int model)
    {
        Params p;
        p.model = (float) model;
        p.resonance = 1.0f;
        p.drive = 1.0f;
        p.sync = 1.0f;
        p.osc3Level = 1.0f;
        p.noiseLevel = 0.5f;
        p.pwmAmount = 1.0f;
        p.pmFilterEnv = 1.0f;
        p.pmOscB = 1.0f;
        p.pmToFreq = p.pmToPW = p.pmToFilter = 1.0f;
        p.arpSoloist = 1.0f;
        p.voices = 10.0f;
        p.glide = 0.1f;
        p.age = 1.0f;
        p.slop = 1.0f;
        p.lfo1Pitch = 2.0f;
        p.lfo2Cutoff = 4.0f;
        p.bendRange = 12.0f;
        p.atCutoff = 4.0f;
        p.wheelCutoff = 4.0f;
        p.level = 1.0f;
        return p;
    }
}

TEST_CASE ("Analog engine renders finite, bounded audio for every model and sample rate", "[analog]")
{
    juce::ScopedNoDenormals noDenormals;

    const int model = GENERATE (0, 1, 2);
    const double sr = GENERATE (44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0);
    INFO ("model " << model << " @ " << sr << " Hz");

    AnalogSynth synth;
    synth.setParams (extremeParams (model));
    synth.prepare (sr, blockSize);

    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    RenderStats stats;

    const int totalBlocks = (int) (2.0 * sr / blockSize);
    const int releaseBlock = totalBlocks / 2;

    for (int b = 0; b < totalBlocks; ++b)
    {
        if (b == 0)
        {
            for (int note : { 48, 55, 60, 64, 67, 72 })
                midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 110), 0);
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 127), 10);
            midi.addEvent (juce::MidiMessage::channelPressureChange (1, 127), 20);
            midi.addEvent (juce::MidiMessage::pitchWheel (1, 16383), 30);
        }
        else if (b == releaseBlock)
        {
            for (int note : { 48, 55, 60, 64, 67, 72 })
                midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
        }

        renderBlock (synth, buffer, midi, stats);
    }

    REQUIRE (stats.finite);
    REQUIRE (stats.peak < 20.0f);
    REQUIRE (stats.rms() > 1.0e-3);
}

TEST_CASE ("Default patches make sound and release to silence", "[analog]")
{
    juce::ScopedNoDenormals noDenormals;

    const int model = GENERATE (0, 1, 2);
    const bool unison = GENERATE (false, true);
    INFO ("model " << model << " unison " << unison);

    Params p;
    p.model = (float) model;
    p.unison = unison ? 1.0f : 0.0f;

    AnalogSynth synth;
    synth.setParams (p);
    synth.prepare (48000.0, blockSize);

    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    RenderStats playing, released;

    midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
    midi.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100), 100);
    for (int b = 0; b < 50; ++b)
        renderBlock (synth, buffer, midi, playing);

    midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
    midi.addEvent (juce::MidiMessage::noteOff (1, 64), 0);
    for (int b = 0; b < 400; ++b)
        renderBlock (synth, buffer, midi, released);

    REQUIRE (playing.finite);
    REQUIRE (playing.rms() > 1.0e-3);
    REQUIRE (released.finite);
    REQUIRE (synth.getNumActiveVoices() == 0);
}

TEST_CASE ("Switching models while notes play stays safe", "[analog]")
{
    juce::ScopedNoDenormals noDenormals;

    AnalogSynth synth;
    Params p = extremeParams (0);
    synth.setParams (p);
    synth.prepare (96000.0, blockSize);

    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    RenderStats stats;

    for (int b = 0; b < 300; ++b)
    {
        if (b % 20 == 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, 40 + b % 30, (juce::uint8) 90), 5);
        if (b % 20 == 10)
            midi.addEvent (juce::MidiMessage::noteOff (1, 40 + (b - 10) % 30), 5);

        if (b % 50 == 25)
        {
            p.model = (float) ((b / 50) % 3);
            p.unison = (b / 50) % 2 == 0 ? 1.0f : 0.0f;
            synth.setParams (p);
        }

        renderBlock (synth, buffer, midi, stats);
    }

    REQUIRE (stats.finite);
    REQUIRE (stats.peak < 20.0f);
}
