#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <juce_audio_formats/juce_audio_formats.h>
#include "dsp/tapes/TapeSampleLibrary.h"
#include "dsp/tapes/TapesSynth.h"
#include <cmath>

using namespace CrazyDiamondMachine;
using namespace CrazyDiamondMachine::Tapes;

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
        TapesSynth synth;
        Params params;
        juce::AudioBuffer<float> buffer { 2, blockSize };
        juce::MidiBuffer midi;
        double sampleRate;
        std::vector<float> capture; // left channel, when enabled
        bool capturing = false;

        explicit Rig (double sr) : sampleRate (sr) { synth.prepare (sr, blockSize); }

        void noteOn (int note, int velocity = 100) { midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) velocity), 0); }
        void noteOff (int note) { midi.addEvent (juce::MidiMessage::noteOff (1, note), 0); }

        Stats run (double seconds)
        {
            Stats stats;
            const auto blocks = (int) std::ceil (seconds * sampleRate / blockSize);

            for (int b = 0; b < blocks; ++b)
            {
                buffer.clear();
                synth.setParams (params);
                synth.render (buffer, midi, blockSize);
                midi.clear();

                for (int i = 0; i < blockSize; ++i)
                {
                    const float y = buffer.getSample (0, i);
                    stats.finite = stats.finite && std::isfinite (y);
                    stats.peak = std::max (stats.peak, std::abs (y));
                    stats.energy += (double) y * y;
                    ++stats.samples;
                    if (capturing)
                        capture.push_back (y);
                }
            }
            return stats;
        }
    };

    /** Frequency from rising zero crossings (linearly interpolated). */
    double measureFrequency (const std::vector<float>& x, double sampleRate)
    {
        double first = -1.0, last = -1.0;
        int crossings = 0;
        for (size_t i = 1; i < x.size(); ++i)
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

    SampleSet makeSineSet (double frequency, int rootNote, double sampleRate, double seconds)
    {
        SampleSet set;
        SampleSet::Sample s;
        s.sampleRate = sampleRate;
        s.rootNote = rootNote;
        const auto n = (int) (seconds * sampleRate);
        s.audio.setSize (1, n);
        for (int i = 0; i < n; ++i)
            s.audio.setSample (0, i, 0.5f * (float) std::sin (2.0 * 3.14159265358979 * frequency * i / sampleRate));
        set.samples.push_back (std::move (s));
        set.buildKeyMap();
        return set;
    }

    Params cleanParams()
    {
        Params p;
        p.wow = p.flutter = p.saturation = p.hiss = p.condition = 0.0f;
        return p;
    }

    void writeWav (const juce::File& file, int numChannels, double frequency)
    {
        juce::AudioBuffer<float> audio (numChannels, 22050);
        for (int ch = 0; ch < numChannels; ++ch)
            for (int i = 0; i < audio.getNumSamples(); ++i)
                audio.setSample (ch, i, 0.4f * (float) std::sin (2.0 * 3.14159265358979 * frequency * i / 44100.0));

        std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
        REQUIRE (stream != nullptr);

        juce::WavAudioFormat wav;
        auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}
                                                       .withSampleRate (44100.0)
                                                       .withNumChannels (numChannels)
                                                       .withBitsPerSample (16));
        REQUIRE (writer != nullptr);
        REQUIRE (writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples()));
    }
}

//==============================================================================
TEST_CASE ("Tapes: every voice is bounded and audible at every sample rate", "[tapes]")
{
    const double sampleRate = GENERATE (44100.0, 48000.0, 96000.0, 192000.0);

    for (int voice = 0; voice < numVoices; ++voice)
    {
        INFO ("sample rate " << sampleRate << ", voice " << voice);
        Rig rig (sampleRate);
        rig.params.voice = (float) voice;
        rig.params.tone = 1.0f;          // brightest setting: worst case for peaks
        rig.params.saturation = 1.0f;

        for (int note : { 36, 48, 55, 60, 64, 67, 72, 79 })
            rig.noteOn (note, 127);

        const auto held = rig.run (1.5);
        CHECK (held.finite);
        CHECK (held.peak < 2.0f);
        CHECK (held.rms() > 1.0e-3);

        for (int note : { 36, 48, 55, 60, 64, 67, 72, 79 })
            rig.noteOff (note);

        const auto released = rig.run (1.0);
        CHECK (released.finite);
        CHECK (rig.synth.getNumActiveVoices() == 0);
    }
}

TEST_CASE ("Tapes: notes stop after 8 seconds of tape (switchable)", "[tapes]")
{
    Rig limited (44100.0);
    limited.noteOn (60);
    limited.run (8.2);
    CHECK (limited.synth.getNumActiveVoices() == 0);
    const auto after = limited.run (0.5);
    CHECK (after.peak == 0.0f); // tape ran out: no tone and no hiss

    Rig unlimited (44100.0);
    unlimited.params.tapeLimit = 0.0f;
    unlimited.noteOn (60);
    unlimited.run (9.5);
    CHECK (unlimited.synth.getNumActiveVoices() == 1);
}

TEST_CASE ("Tapes: Speed changes the tape length like the real speed knob", "[tapes]")
{
    // +2 semitones runs the tape 12% faster: it ends at about 7.13 s instead of 8 s.
    Rig fast (44100.0);
    fast.params.speed = 1.0f;
    fast.noteOn (60);
    fast.run (7.3);
    CHECK (fast.synth.getNumActiveVoices() == 0);

    Rig normal (44100.0);
    normal.noteOn (60);
    normal.run (7.3);
    CHECK (normal.synth.getNumActiveVoices() == 1);

    // -2 semitones: the tape lasts about 8.98 s.
    Rig slow (44100.0);
    slow.params.speed = -1.0f;
    slow.noteOn (60);
    slow.run (8.5);
    CHECK (slow.synth.getNumActiveVoices() == 1);
}

TEST_CASE ("Tapes: velocity is ignored by default and works when switched on", "[tapes]")
{
    auto level = [] (bool velocityOn, int velocity)
    {
        Rig rig (48000.0);
        rig.params = cleanParams();
        rig.params.velocity = velocityOn ? 1.0f : 0.0f;
        rig.noteOn (60, velocity);
        return rig.run (1.0).rms();
    };

    CHECK (std::abs (level (false, 127) - level (false, 30)) < 1.0e-6 * level (false, 127));
    CHECK (level (true, 30) < 0.6 * level (true, 127));
}

TEST_CASE ("Tapes: per-key condition is deterministic and varies between keys", "[tapes]")
{
    float minimum = 1.0f, maximum = -1.0f;
    for (int note = 0; note < 128; ++note)
    {
        const float h = TapesSynth::keyHash (note, 2);
        CHECK (h >= -1.0f);
        CHECK (h <= 1.0f);
        CHECK (h == TapesSynth::keyHash (note, 2));
        minimum = std::min (minimum, h);
        maximum = std::max (maximum, h);
    }
    CHECK (maximum - minimum > 1.0f);

    auto level = [] (float condition)
    {
        Rig rig (48000.0);
        rig.params = cleanParams();
        rig.params.condition = condition;
        rig.noteOn (61);
        return rig.run (1.0).rms();
    };
    CHECK (std::abs (level (1.0f) - level (0.0f)) > 1.0e-4);
}

TEST_CASE ("Tapes: sample mode plays at the right pitch, follows Speed, and maps keys", "[tapes]")
{
    const auto set = makeSineSet (440.0, 69, 44100.0, 3.0);

    auto pitch = [&set] (int note, float speed)
    {
        Rig rig (48000.0); // also checks resampling from 44.1 kHz
        rig.params = cleanParams();
        rig.params.source = (float) Source::Samples;
        rig.params.speed = speed;
        rig.synth.setSampleSet (&set);
        rig.noteOn (note);
        rig.run (0.2);
        rig.capturing = true;
        rig.run (1.0);
        return measureFrequency (rig.capture, 48000.0);
    };

    CHECK (std::abs (pitch (69, 0.0f) / 440.0 - 1.0) < 0.003);
    CHECK (std::abs (pitch (69, 1.0f) / (440.0 * std::exp2 (2.0 / 12.0)) - 1.0) < 0.003);
    CHECK (std::abs (pitch (71, 0.0f) / (440.0 * std::exp2 (2.0 / 12.0)) - 1.0) < 0.003); // nearest sample, transposed
}

TEST_CASE ("Tapes: voice stealing keeps polyphony bounded", "[tapes]")
{
    Rig rig (44100.0);
    for (int note = 30; note < 80; ++note)
        rig.noteOn (note, 127);

    const auto stats = rig.run (0.5);
    CHECK (stats.finite);
    CHECK (stats.peak < 2.0f);
    CHECK (rig.synth.getNumActiveVoices() == TapesSynth::maxVoices);
}

//==============================================================================
TEST_CASE ("Tapes loader: note names and numbers in file names", "[tapes][loader]")
{
    CHECK (TapeSampleLibrary::parseNoteFromFilename ("C4") == 60);
    CHECK (TapeSampleLibrary::parseNoteFromFilename ("A4") == 69);
    CHECK (TapeSampleLibrary::parseNoteFromFilename ("F#2") == 42);
    CHECK (TapeSampleLibrary::parseNoteFromFilename ("Db5") == 73);
    CHECK (TapeSampleLibrary::parseNoteFromFilename ("C-1") == 0);
    CHECK (TapeSampleLibrary::parseNoteFromFilename ("Cello C3") == 48);
    CHECK (TapeSampleLibrary::parseNoteFromFilename ("MkII Flute A#3") == 58);
    CHECK (TapeSampleLibrary::parseNoteFromFilename ("Violins_060") == 60);
    CHECK (TapeSampleLibrary::parseNoteFromFilename ("Flute") == -1);
    CHECK (TapeSampleLibrary::parseNoteFromFilename ("Strings 500") == -1);
}

TEST_CASE ("Tapes loader: loads a folder, synchronously and on its thread", "[tapes][loader]")
{
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("cdm_tapes_test_" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
    REQUIRE (dir.createDirectory());

    writeWav (dir.getChildFile ("Flute C3.wav"), 1, 130.81);
    writeWav (dir.getChildFile ("Flute_072.wav"), 2, 523.25);
    writeWav (dir.getChildFile ("Flute.wav"), 1, 440.0); // no key in the name: skipped
    dir.getChildFile ("readme.txt").replaceWithText ("not audio");

    SECTION ("synchronous")
    {
        juce::String error;
        const auto set = TapeSampleLibrary::loadFolder (dir, error);
        REQUIRE (set != nullptr);
        REQUIRE (set->samples.size() == 2);

        auto rootOf = [&] (int note) { return set->samples[(size_t) set->nearest[(size_t) note]].rootNote; };
        CHECK (rootOf (0) == 48);
        CHECK (rootOf (60) == 48); // equidistant: the lower sample
        CHECK (rootOf (61) == 72);
        CHECK (rootOf (127) == 72);

        for (const auto& s : set->samples)
        {
            CHECK (s.audio.getNumChannels() == 1);
            CHECK (s.audio.getNumSamples() == 22050);
            CHECK (s.audio.getMagnitude (0, 0, s.audio.getNumSamples()) > 0.3f);
        }

        CHECK (TapeSampleLibrary::loadFolder (dir.getChildFile ("missing"), error) == nullptr);
    }

    SECTION ("background thread")
    {
        TapeSampleLibrary library;
        auto waitFor = [&] (TapeSampleLibrary::Status wanted)
        {
            for (int i = 0; i < 500 && library.getStatus() != wanted; ++i)
                juce::Thread::sleep (20);
            return library.getStatus() == wanted;
        };

        CHECK (library.acquireForBlock() == nullptr);
        library.releaseBlock();

        library.requestLoad (dir);
        REQUIRE (waitFor (TapeSampleLibrary::Status::Ready));
        const auto* set = library.acquireForBlock();
        REQUIRE (set != nullptr);
        CHECK (set->samples.size() == 2);
        CHECK (library.getNumLoaded() == 2);
        CHECK (library.getLoadedFolder() == dir.getFullPathName());
        library.releaseBlock();

        library.requestLoad (dir.getChildFile ("missing"));
        REQUIRE (waitFor (TapeSampleLibrary::Status::Failed));
        CHECK (library.acquireForBlock() != nullptr); // a failed load keeps the previous set
        library.releaseBlock();

        library.requestLoad (juce::File());
        REQUIRE (waitFor (TapeSampleLibrary::Status::Empty));
        CHECK (library.acquireForBlock() == nullptr);
        library.releaseBlock();
    }

    dir.deleteRecursively();
}
