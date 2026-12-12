#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include "dsp/ems/EmsSynth.h"
#include <cmath>

using namespace CrazyDiamondMachine;
using namespace CrazyDiamondMachine::Ems;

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

    void renderBlock (EmsSynth& synth, juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, Stats& stats)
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
}

//==============================================================================
TEST_CASE ("EMS diode filter stays finite and bounded at maximum resonance", "[ems][filter]")
{
    juce::ScopedNoDenormals noDenormals;
    const double sr = GENERATE (44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0);

    for (const double cutoff : { 20.0, 200.0, 2000.0, 10000.0, 18000.0, sr })
    {
        INFO ("sr " << sr << " cutoff " << cutoff);
        DiodeFilter f;
        f.setSampleRate (sr);
        f.setResonance (1.0f);
        f.setCutoff ((float) cutoff);

        Analog::Rng rng (11);
        bool finite = true;
        float peak = 0.0f;
        for (int i = 0; i < (int) sr; ++i)
        {
            const float x = i < (int) sr / 2 ? 3.0f * rng.bipolar() : 0.0f;
            const float y = f.process (x, rng.bipolar());
            finite = finite && std::isfinite (y);
            peak = std::max (peak, std::abs (y));
        }

        REQUIRE (finite);
        REQUIRE (peak < 20.0f);
    }
}

TEST_CASE ("EMS diode filter survives fast sweeps and self-oscillates", "[ems][filter]")
{
    juce::ScopedNoDenormals noDenormals;
    const double sr = GENERATE (44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0);
    INFO ("sr " << sr);

    DiodeFilter sweep;
    sweep.setSampleRate (sr);
    sweep.setResonance (1.0f);
    Analog::Rng rng (5);
    bool finite = true;
    float peak = 0.0f;
    for (int i = 0; i < (int) sr; ++i)
    {
        const double t = std::fmod (i * 15.0 / sr, 1.0);
        sweep.setCutoff ((float) (20.0 * std::pow (900.0, t < 0.5 ? 2.0 * t : 2.0 - 2.0 * t)));
        const float y = sweep.process (4.0f * rng.bipolar(), rng.bipolar());
        finite = finite && std::isfinite (y);
        peak = std::max (peak, std::abs (y));
    }
    REQUIRE (finite);
    REQUIRE (peak < 20.0f);

    DiodeFilter osc;
    osc.setSampleRate (sr);
    osc.setResonance (1.0f);
    osc.setCutoff (1000.0f);
    const int n = (int) (2.0 * sr), tail = (int) (0.1 * sr);
    double energy = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const float y = osc.process (i == 0 ? 0.01f : 0.0f, 0.0f);
        if (i >= n - tail)
            energy += (double) y * y;
    }
    REQUIRE (std::sqrt (energy / tail) > 0.01);
}

TEST_CASE ("EMS diode filter rings down below self-oscillation", "[ems][filter]")
{
    juce::ScopedNoDenormals noDenormals;
    const double sr = GENERATE (44100.0, 96000.0, 192000.0);

    for (const float cutoff : { 200.0f, 2000.0f, 10000.0f })
    {
        INFO ("sr " << sr << " cutoff " << cutoff);
        DiodeFilter f;
        f.setSampleRate (sr);
        f.setResonance (0.8f);
        f.setCutoff (cutoff);

        Analog::Rng rng (2);
        for (int i = 0; i < (int) (0.2 * sr); ++i)
            f.process (rng.bipolar(), 0.0f);

        float tailPeak = 0.0f;
        const int n = (int) (2.0 * sr);
        for (int i = 0; i < n; ++i)
        {
            const float y = f.process (0.0f, 0.0f);
            if (i >= n - (int) (0.1 * sr))
                tailPeak = std::max (tailPeak, std::abs (y));
        }
        REQUIRE (tailPeak < 1.0e-3f);
    }
}

TEST_CASE ("Spring reverb is stable and decays at maximum decay", "[ems][reverb]")
{
    juce::ScopedNoDenormals noDenormals;
    const double sr = GENERATE (44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0);
    INFO ("sr " << sr);

    SpringReverb reverb;
    reverb.prepare (sr);
    reverb.setParameters (1.0f, 1.0f);

    Analog::Rng rng (9);
    float peak = 0.0f, tailPeak = 0.0f;
    bool finite = true;
    const int n = (int) (6.0 * sr);

    for (int i = 0; i < n; ++i)
    {
        const float x = i < (int) (0.5 * sr) ? rng.bipolar() : 0.0f;
        float l = 0.0f, r = 0.0f;
        reverb.process (x, l, r);
        finite = finite && std::isfinite (l) && std::isfinite (r);
        peak = std::max ({ peak, std::abs (l), std::abs (r) });
        if (i >= n - (int) (0.1 * sr))
            tailPeak = std::max ({ tailPeak, std::abs (l), std::abs (r) });
    }

    REQUIRE (finite);
    REQUIRE (peak < 20.0f);
    REQUIRE (tailPeak < 1.0e-3f);
}

//==============================================================================
TEST_CASE ("Step sequencer free-runs at the host tempo", "[ems][seq]")
{
    StepSequencer seq;
    seq.reset();

    const double sr = 48000.0;
    const double inc = StepSequencer::stepsPerSample (120.0, 3, sr); // 1/16 at 120 bpm = 8 steps/s
    int steps = 0, lastStep = -1;
    bool inOrder = true;

    for (int i = 0; i < (int) (1.01 * sr); ++i)
    {
        const auto t = seq.tick (inc, 16, 0.5f);
        if (t.newStep)
        {
            inOrder = inOrder && t.step == lastStep + 1;
            lastStep = t.step;
            ++steps;
        }
    }

    REQUIRE (steps == 9); // steps 1..9 start within 1.01 s
    REQUIRE (inOrder);
}

TEST_CASE ("Step sequencer locks to the host song position", "[ems][seq]")
{
    StepSequencer seq;
    seq.reset();

    // ppq 1.25 at 1/16 (0.25 beats per step) is step index 5.
    seq.setPosition (1.25 / StepSequencer::beatsPerStep (3));
    const auto t = seq.tick (1.0e-6, 16, 0.5f);
    REQUIRE (t.newStep);
    REQUIRE (t.step == 5);

    // Wraps around the pattern length.
    seq.setPosition (5.0 / StepSequencer::beatsPerStep (3)); // index 20 -> step 4 of 16
    REQUIRE (seq.tick (1.0e-6, 16, 0.5f).step == 4);
}

//==============================================================================
TEST_CASE ("EMS sequencer plays the engine on its own", "[ems]")
{
    juce::ScopedNoDenormals noDenormals;

    Params p;
    p.seqOn = 1.0f;
    p.seqRun = (float) SeqRun::Free;
    p.seqSteps = 8.0f;

    EmsSynth synth;
    synth.setParams (p);
    synth.prepare (48000.0, blockSize);

    Transport transport;
    transport.bpm = 120.0;
    synth.setTransport (transport);

    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi; // no MIDI at all
    Stats stats;

    const int blocks = (int) (2.0 * 48000.0 / blockSize);
    for (int b = 0; b < blocks; ++b)
        renderBlock (synth, buffer, midi, stats);

    REQUIRE (synth.isSequencerRunning());
    REQUIRE (stats.finite);
    REQUIRE (stats.rms() > 1.0e-3);
    REQUIRE (synth.getStepTriggerCount() >= 15);
    REQUIRE (synth.getStepTriggerCount() <= 17);
}

TEST_CASE ("EMS sequencer follows host transport in Host Play mode", "[ems]")
{
    juce::ScopedNoDenormals noDenormals;

    Params p;
    p.seqOn = 1.0f;
    p.seqRun = (float) SeqRun::HostPlay;
    p.seqSteps = 16.0f;

    EmsSynth synth;
    synth.setParams (p);
    synth.prepare (48000.0, blockSize);

    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    Stats stats;

    Transport stopped;
    synth.setTransport (stopped);
    renderBlock (synth, buffer, midi, stats);
    REQUIRE_FALSE (synth.isSequencerRunning());

    Transport playing;
    playing.isPlaying = true;
    playing.hasPpq = true;
    playing.ppqPosition = 1.25;
    synth.setTransport (playing);
    renderBlock (synth, buffer, midi, stats);

    REQUIRE (synth.isSequencerRunning());
    REQUIRE (synth.getCurrentStep() == 5);
}

TEST_CASE ("EMS engine stays finite and bounded with every pin at full", "[ems]")
{
    juce::ScopedNoDenormals noDenormals;
    const double sr = GENERATE (44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0);
    INFO ("sr " << sr);

    Params p;
    for (int s = 0; s < numSources; ++s)
        for (int d = 0; d < numDestinations; ++d)
            p.pins[s][d] = ((s + d) % 2 == 0) ? 1.0f : -1.0f;
    p.resonance = 1.0f;
    p.osc1Saw = p.osc2Tri = p.osc3Square = 1.0f;
    p.noiseColour = 1.0f;
    p.envRepeat = 1.0f;
    p.envVca = 0.0f; // drone: always sounding
    p.reverbMix = 1.0f;
    p.reverbDecay = 1.0f;
    p.drift = 1.0f;
    p.level = 1.0f;
    p.seqOn = 1.0f;
    p.seqRate = 5.0f;

    EmsSynth synth;
    synth.setParams (p);
    synth.prepare (sr, blockSize);

    Transport transport;
    transport.bpm = 200.0;
    synth.setTransport (transport);

    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    Stats stats;

    const int blocks = (int) (1.5 * sr / blockSize);
    for (int b = 0; b < blocks; ++b)
    {
        if (b == 0)
        {
            midi.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100), 0);
            midi.addEvent (juce::MidiMessage::pitchWheel (1, 0), 10);
        }
        renderBlock (synth, buffer, midi, stats);
    }

    REQUIRE (stats.finite);
    REQUIRE (stats.peak <= 2.01f);
    REQUIRE (stats.rms() > 1.0e-3);
}

TEST_CASE ("EMS keyboard plays when the sequencer is off, and joystick follows its MIDI CC", "[ems]")
{
    juce::ScopedNoDenormals noDenormals;

    Params p;
    p.joyXcc = 1.0f; // mod wheel drives joystick X

    EmsSynth synth;
    synth.setParams (p);
    synth.prepare (48000.0, blockSize);

    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    Stats stats;

    midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100), 0);
    midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 127), 0);
    for (int b = 0; b < 100; ++b)
        renderBlock (synth, buffer, midi, stats);

    REQUIRE_FALSE (synth.isSequencerRunning());
    REQUIRE (stats.finite);
    REQUIRE (stats.rms() > 1.0e-3);
    REQUIRE (synth.getJoystickX() > 0.9f);
}
