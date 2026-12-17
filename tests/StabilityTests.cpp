#include <catch2/catch_test_macros.hpp>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "dsp/fx/FxChain.h"
#include "engines/EngineRegistry.h"
#include "layers/Layer.h"
#include <algorithm>
#include <chrono>
#include <cfloat>
#include <cmath>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>

/*
    Whole-plugin stability tests: the real PluginProcessor, driven like a host would.

    - every parameter and state property survives save / restore
    - every engine at 44.1-192 kHz and buffer sizes 16-2048 (and irregular blocks)
    - DSP decays to true zero without denormals, even without flush-to-zero
    - no clicks on note on / off, retrigger, voice stealing, engine switch, layer off, preset change
    - CPU benchmark of two layers at full polyphony (hidden tag; CI runs it and prints a table)
*/

using namespace CrazyDiamondMachine;

namespace
{
    enum EngineIndex { sine = 0, analog, ems, tapes, combo, guitar, rhythm, numEngines };

    const char* enginePrefix (int engine)
    {
        switch (engine)
        {
            case analog: return "an_";
            case ems:    return "ems_";
            case tapes:  return "tp_";
            case combo:  return "ck_";
            case guitar: return "gt_";
            case rhythm: return "rb_";
            default:     return "sine_";
        }
    }

    juce::String engineName (int engine) { return EngineRegistry::getEngineNames()[engine]; }

    bool isSubnormal (float x) { return x != 0.0f && std::abs (x) < FLT_MIN; }

    /** The plugin driven like a host: MIDI scheduled in samples, output recorded. */
    struct Host
    {
        std::unique_ptr<PluginProcessor> processor = std::make_unique<PluginProcessor>();
        double sampleRate = 48000.0;
        int blockSize = 256;
        juce::int64 position = 0;
        std::vector<std::pair<juce::int64, juce::MidiMessage>> events;
        std::vector<float> left, right;
        std::function<int()> nextBlockSize; // irregular block sizes, if set

        void prepare (double rate, int size)
        {
            sampleRate = rate;
            blockSize = size;
            processor->setRateAndBufferSizeDetails (rate, size);
            processor->prepareToPlay (rate, size);
        }

        juce::RangedAudioParameter& param (const juce::String& id)
        {
            auto* p = processor->getState().getParameter (id);
            INFO ("parameter " << id);
            REQUIRE (p != nullptr);
            return *p;
        }

        void set (const juce::String& id, float value) { auto& p = param (id); p.setValueNotifyingHost (p.convertTo0to1 (value)); }
        void setLayer (int layer, const juce::String& key, float value) { set ("layer" + juce::String (layer + 1) + "_" + key, value); }

        void setEngine (int layer, int engine, const std::map<juce::String, float>& engineParams = {})
        {
            setLayer (layer, "enabled", 1.0f);
            setLayer (layer, "engine", (float) engine);
            for (const auto& [key, value] : engineParams)
                setLayer (layer, enginePrefix (engine) + key, value);
        }

        void allEffectsOn()
        {
            for (const auto* fx : { "phaser", "rotary", "chorus", "echo", "spring", "hall", "gated" })
                set ("fx_" + juce::String (fx) + "_bypass", 0.0f);
        }

        juce::int64 samples (double seconds) const { return (juce::int64) std::llround (seconds * sampleRate); }
        juce::int64 now() const { return position; }

        void noteOn (juce::int64 at, int note, float velocity = 0.8f) { events.push_back ({ at, juce::MidiMessage::noteOn (1, note, velocity) }); }
        void noteOff (juce::int64 at, int note) { events.push_back ({ at, juce::MidiMessage::noteOff (1, note) }); }

        void render (juce::int64 numSamples, bool record = true)
        {
            const auto end = position + numSamples;
            juce::AudioBuffer<float> block (2, juce::jmax (blockSize, 4096));
            juce::MidiBuffer midi;

            while (position < end)
            {
                int n = nextBlockSize != nullptr ? nextBlockSize() : blockSize;
                n = (int) std::min<juce::int64> (juce::jmax (1, n), end - position);
                if (n > block.getNumSamples())
                    block.setSize (2, n);

                juce::AudioBuffer<float> view (block.getArrayOfWritePointers(), 2, n);
                midi.clear();
                for (const auto& [at, message] : events)
                    if (at >= position && at < position + n)
                        midi.addEvent (message, (int) (at - position));

                processor->processBlock (view, midi);

                if (record)
                    for (int i = 0; i < n; ++i)
                    {
                        left.push_back (view.getSample (0, i));
                        right.push_back (view.getSample (1, i));
                    }

                position += n;
            }
        }

        void renderSeconds (double seconds) { render (samples (seconds)); }

        float peak (juce::int64 from, juce::int64 to) const
        {
            float p = 0.0f;
            for (auto i = std::max<juce::int64> (0, from); i < std::min<juce::int64> (to, (juce::int64) left.size()); ++i)
                p = std::max ({ p, std::abs (left[(size_t) i]), std::abs (right[(size_t) i]) });
            return p;
        }

        float rms (juce::int64 from, juce::int64 to) const
        {
            double sum = 0.0;
            juce::int64 count = 0;
            for (auto i = std::max<juce::int64> (0, from); i < std::min<juce::int64> (to, (juce::int64) left.size()); ++i, ++count)
                sum += 0.5 * ((double) left[(size_t) i] * left[(size_t) i] + (double) right[(size_t) i] * right[(size_t) i]);
            return count > 0 ? (float) std::sqrt (sum / (double) count) : 0.0f;
        }

        /** Largest second difference (|x[n] - 2x[n-1] + x[n-2]|) in [from, to): steps and kinks show up here. */
        float roughness (juce::int64 from, juce::int64 to) const
        {
            float r = 0.0f;
            for (auto i = std::max<juce::int64> (2, from); i < std::min<juce::int64> (to, (juce::int64) left.size()); ++i)
                for (const auto* x : { &left, &right })
                {
                    const auto& v = *x;
                    r = std::max (r, std::abs (v[(size_t) i] - 2.0f * v[(size_t) i - 1] + v[(size_t) i - 2]));
                }
            return r;
        }

        void requireClean() const
        {
            int nonFinite = 0, subnormal = 0;
            for (const auto* x : { &left, &right })
                for (const float v : *x)
                {
                    nonFinite += std::isfinite (v) ? 0 : 1;
                    subnormal += isSubnormal (v) ? 1 : 0;
                }
            CHECK (nonFinite == 0);
            CHECK (subnormal == 0);
        }
    };

    /** Notes that every engine answers: a chord in the middle, plus the Rhythm Box kick, snare and hat. */
    const std::vector<int> testNotes { 36, 38, 42, 60, 64, 67 };
}

//==============================================================================
TEST_CASE ("Every parameter and state property survives save and restore", "[stability]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PluginProcessor original;
    juce::Random random (20261217);

    // Random values everywhere (choices, ints and bools included).
    for (auto* p : original.getParameters())
        p->setValueNotifyingHost (random.nextFloat());

    auto& state = original.getState().state;
    state.setProperty ("preset_name", "Round Trip", nullptr);
    state.setProperty ("ui_scale", 1.5, nullptr);
    state.setProperty ("ui_layer", 1, nullptr);
    state.setProperty ("layer2_tapes_folder", "/no/such/folder", nullptr);

    juce::MemoryBlock saved;
    original.getStateInformation (saved);
    REQUIRE (saved.getSize() > 0);

    PluginProcessor restored;
    restored.setStateInformation (saved.getData(), (int) saved.getSize());

    int compared = 0;
    for (auto* p : original.getParameters())
    {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p);
        REQUIRE (ranged != nullptr);
        auto* copy = restored.getState().getParameter (ranged->paramID);
        INFO ("parameter " << ranged->paramID);
        REQUIRE (copy != nullptr);
        // Compare real values: bools and choices store the raw value they were given but save the snapped one.
        const float expected = ranged->convertFrom0to1 (ranged->getValue());
        const float actual = copy->convertFrom0to1 (copy->getValue());
        const auto& range = ranged->getNormalisableRange();
        INFO ("expected " << expected << ", restored " << actual);
        CHECK (std::abs (actual - expected) <= 1.0e-5f * (range.end - range.start));
        ++compared;
    }
    CHECK (compared == (int) original.getParameters().size());

    const auto& restoredState = restored.getState().state;
    for (const auto* property : { "preset_name", "ui_scale", "ui_layer", "layer2_tapes_folder" })
    {
        INFO ("property " << property);
        CHECK (restoredState.getProperty (property) == state.getProperty (property));
    }

    // Saving the restored copy gives the same state again.
    juce::MemoryBlock resaved;
    restored.getStateInformation (resaved);
    auto first = juce::AudioProcessor::getXmlFromBinary (saved.getData(), (int) saved.getSize());
    auto second = juce::AudioProcessor::getXmlFromBinary (resaved.getData(), (int) resaved.getSize());
    REQUIRE (first != nullptr);
    REQUIRE (second != nullptr);
    // Report the first line that differs, if any.
    juce::StringArray a, b;
    a.addLines (first->toString());
    b.addLines (second->toString());
    juce::String difference;
    const auto sameParam = [] (const juce::String& x, const juce::String& y)
    {
        // Float values may differ in the last digits after a round trip through the normalised range.
        const auto id = [] (const juce::String& s) { return s.fromFirstOccurrenceOf ("id=\"", false, false).upToFirstOccurrenceOf ("\"", false, false); };
        const auto value = [] (const juce::String& s) { return s.fromFirstOccurrenceOf ("value=\"", false, false).upToFirstOccurrenceOf ("\"", false, false).getDoubleValue(); };
        return x.contains ("<PARAM ") && id (x) == id (y)
            && std::abs (value (x) - value (y)) <= 1.0e-5 * juce::jmax (1.0, std::abs (value (x)));
    };
    for (int i = 0; i < juce::jmax (a.size(), b.size()) && difference.isEmpty(); ++i)
        if (a[i] != b[i] && ! sameParam (a[i], b[i]))
            difference = "line " + juce::String (i + 1) + ": saved \"" + a[i].trim() + "\", re-saved \"" + b[i].trim() + "\"";
    INFO (difference);
    CHECK (difference.isEmpty());
}

TEST_CASE ("Corrupt or foreign state is ignored", "[stability]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PluginProcessor processor;
    processor.getState().getParameter ("master_volume")->setValueNotifyingHost (0.25f);
    const float before = processor.getState().getParameter ("master_volume")->getValue();

    juce::Random random (7);
    juce::MemoryBlock garbage (4096);
    for (size_t i = 0; i < garbage.getSize(); ++i)
        garbage[i] = (char) random.nextInt (256);
    processor.setStateInformation (garbage.getData(), (int) garbage.getSize());
    processor.setStateInformation (nullptr, 0);

    juce::MemoryBlock foreign;
    juce::AudioProcessor::copyXmlToBinary (juce::XmlElement ("SomeOtherPlugin"), foreign);
    processor.setStateInformation (foreign.getData(), (int) foreign.getSize());

    CHECK (processor.getState().getParameter ("master_volume")->getValue() == before);
}

//==============================================================================
TEST_CASE ("Every engine plays cleanly at 44.1-192 kHz with buffers of 16-2048 samples", "[stability]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    const double rates[] = { 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 };
    const int sizes[] = { 16, 128, 2048, -1 }; // -1: irregular blocks of 1-1500 samples, some bigger than announced

    for (int engine = 0; engine < numEngines; ++engine)
    {
        std::map<double, float> levelAtRate;

        for (const double rate : rates)
            for (const int size : sizes)
            {
                INFO (engineName (engine).toStdString() << " at " << rate << " Hz, block " << size);

                Host host;
                host.prepare (rate, size > 0 ? size : 512);
                juce::Random random (42);
                if (size < 0)
                    host.nextBlockSize = [&random] { return 1 + random.nextInt (1500); };

                // Layer A: the engine under test. Layer B: a second engine on top, all effects on.
                host.setEngine (0, engine);
                host.setEngine (1, engine == analog ? combo : analog);
                host.allEffectsOn();

                for (const int note : testNotes)
                {
                    host.noteOn (host.samples (0.01), note);
                    host.noteOff (host.samples (0.35), note);
                }
                host.renderSeconds (0.6);

                host.requireClean();
                CHECK (host.peak (0, (juce::int64) host.left.size()) < 4.0f);
                const float level = host.rms (host.samples (0.05), host.samples (0.35));
                CHECK (level > 1.0e-4f);

                if (size == 128)
                    levelAtRate[rate] = level;
            }

        // Coefficients scale with the sample rate: the level stays within 6 dB of 48 kHz.
        for (const auto& [rate, level] : levelAtRate)
        {
            INFO (engineName (engine).toStdString() << " level at " << rate << " Hz vs 48 kHz: " << level << " / " << levelAtRate[48000.0]);
            CHECK (level > levelAtRate[48000.0] * 0.5f);
            CHECK (level < levelAtRate[48000.0] * 2.0f);
        }
    }
}

TEST_CASE ("Tuning holds at every sample rate", "[stability]")
{
    juce::ScopedJuceInitialiser_GUI gui;

    for (const double rate : { 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 })
    {
        Host host;
        host.prepare (rate, 256);
        host.setEngine (0, sine);
        host.noteOn (0, 69);
        host.renderSeconds (0.5);

        // Count rising zero crossings over 0.2-0.45 s.
        const auto from = host.samples (0.2), to = host.samples (0.45);
        int crossings = 0;
        juce::int64 firstCrossing = -1, lastCrossing = -1;
        for (auto i = from + 1; i < to; ++i)
            if (host.left[(size_t) i - 1] < 0.0f && host.left[(size_t) i] >= 0.0f)
            {
                if (firstCrossing < 0)
                    firstCrossing = i;
                lastCrossing = i;
                ++crossings;
            }

        REQUIRE (crossings > 10);
        const double frequency = (crossings - 1) * rate / (double) (lastCrossing - firstCrossing);
        INFO ("A4 at " << rate << " Hz plays " << frequency << " Hz");
        CHECK (std::abs (frequency - 440.0) < 2.0);
    }
}

//==============================================================================
TEST_CASE ("Engines and effects decay to true silence without denormals, even without flush-to-zero", "[stability]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::FloatVectorOperations::disableDenormalisedNumberSupport (false); // the worst case: a host that leaves FTZ off
    REQUIRE (! juce::FloatVectorOperations::areDenormalsDisabled());

    constexpr double rate = 48000.0;
    constexpr int block = 256;

    const auto countSubnormals = [] (const juce::AudioBuffer<float>& b, int n)
    {
        int count = 0;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = 0; i < n; ++i)
                count += isSubnormal (b.getSample (ch, i)) ? 1 : 0;
        return count;
    };

    SECTION ("engines")
    {
        PluginProcessor processor; // parameters only: the layer is driven directly, outside processBlock
        for (int engine = 0; engine < numEngines; ++engine)
        {
            INFO (engineName (engine).toStdString());
            processor.getState().getParameter ("layer1_engine")->setValueNotifyingHost (
                processor.getState().getParameter ("layer1_engine")->convertTo0to1 ((float) engine));

            Layer layer (0);
            layer.attachToParameters (processor.getState());
            layer.prepare (rate, block);

            juce::AudioBuffer<float> buffer (2, block);
            juce::MidiBuffer midi;
            int subnormals = 0;
            const int blocks = (int) (20.0 * rate / block); // 20 s: long enough for any release to reach the float floor

            for (int b = 0; b < blocks; ++b)
            {
                midi.clear();
                if (b == 1)
                    for (const int note : testNotes)
                        midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.9f), 0);
                if (b == (int) (0.4 * rate / block))
                    for (const int note : testNotes)
                        midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);

                buffer.clear();
                layer.process (buffer, 0, block, midi, {});
                subnormals += countSubnormals (buffer, block);
            }

            CHECK (subnormals == 0);
        }
    }

    SECTION ("effects")
    {
        Fx::FxChain chain;
        chain.prepare (rate, block);
        Fx::Params params;
        params.phaserBypass = params.rotaryBypass = params.chorusBypass = params.echoBypass = 0.0f;
        params.springBypass = params.hallBypass = params.gatedBypass = 0.0f;
        chain.setParams (params);
        chain.setTempo (120.0);

        juce::AudioBuffer<float> buffer (2, block);
        juce::Random random (3);
        int subnormals = 0;
        double activeSeconds = 0.0, tailSeconds = 0.0;
        const int blocks = (int) (60.0 * rate / block); // the hall and echo ring for a long time
        const int burst = (int) (0.2 * rate / block);

        for (int b = 0; b < blocks; ++b)
        {
            buffer.clear();
            if (b < burst)
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < block; ++i)
                        buffer.setSample (ch, i, random.nextFloat() * 0.5f - 0.25f);

            const auto start = std::chrono::steady_clock::now();
            chain.process (buffer.getWritePointer (0), buffer.getWritePointer (1), block);
            const double elapsed = std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count();

            if (b < burst * 2)
                activeSeconds += elapsed;
            else if (b >= blocks - burst * 2)
                tailSeconds += elapsed;

            subnormals += countSubnormals (buffer, block);
        }

        CHECK (subnormals == 0);

        // Denormals make DSP many times slower; the silent tail must cost no more than the busy start.
        INFO ("effects: " << activeSeconds * 1000.0 << " ms while busy, " << tailSeconds * 1000.0 << " ms at the end of the tail");
        CHECK (tailSeconds < activeSeconds * 4.0 + 0.002);
    }
}

//==============================================================================
namespace
{
    /** Starts a held chord (or single note) and lets it settle. Returns the notes. */
    std::vector<int> holdNotes (Host& host, int engine)
    {
        const std::vector<int> notes = engine == rhythm ? std::vector<int> { 36, 42 }
                                     : (engine == ems || engine == guitar) ? std::vector<int> { 60 }
                                                                           : std::vector<int> { 60, 64, 67 };
        for (const int note : notes)
            host.noteOn (host.now(), note);
        host.renderSeconds (0.3);
        return notes;
    }

    /**
        Checks the waveform around an event is no rougher than the sound itself, either the
        steady sound before the event or the one after it has settled. A click (a step or a
        kink in the waveform) is rougher than both.
    */
    void checkSmoothAround (const Host& host, juce::int64 event, juce::int64 span, const juce::String& what)
    {
        const float before = host.roughness (event - host.samples (0.12), event - 8);
        const float after = host.roughness (event + span + host.samples (0.02), event + span + host.samples (0.12));
        const float around = host.roughness (event - 8, event + span);
        INFO (what.toStdString() << ": roughness " << around << " around the event, " << before << " before it, " << after << " after it");
        CHECK (around <= std::max (before, after) * 1.25f + 0.01f);
    }

    Host makeClickHost (int engine)
    {
        Host host;
        host.prepare (48000.0, 64);
        host.setEngine (0, engine);
        if (engine == rhythm)
            host.setLayer (0, "rb_playMode", 0.0f); // MIDI only
        return host;
    }
}

TEST_CASE ("Notes start and stop without clicks", "[stability][clicks]")
{
    juce::ScopedJuceInitialiser_GUI gui;

    for (int engine = 0; engine < numEngines; ++engine)
    {
        const auto name = engineName (engine);
        INFO (name.toStdString());

        // Note on from silence: no instant jump (plucked guitar and drums are struck on purpose).
        if (engine != guitar && engine != rhythm)
        {
            auto host = makeClickHost (engine);
            host.renderSeconds (0.05);
            const auto onset = host.now() + 10;
            host.noteOn (onset, 60);
            host.renderSeconds (0.4);

            const float start = host.peak (onset, onset + 8);
            const float body = host.peak (onset, onset + host.samples (0.3));
            INFO ("first 8 samples peak " << start << ", note peak " << body);
            CHECK (body > 1.0e-3f);
            CHECK (start <= body * 0.3f);
        }

        // Note off.
        {
            auto host = makeClickHost (engine);
            const auto notes = holdNotes (host, engine);
            const auto release = host.now() + 7;
            for (const int note : notes)
                host.noteOff (release, note);
            host.renderSeconds (0.3);
            checkSmoothAround (host, release, host.samples (0.05), name + " note off");
        }

        // The same key again while it still sounds (a re-picked string or a drum is struck on purpose).
        if (engine != rhythm && engine != guitar)
        {
            auto host = makeClickHost (engine);
            const auto notes = holdNotes (host, engine);
            const auto again = host.now() + 5;
            host.noteOff (again - 1, notes.front());
            host.noteOn (again, notes.front());
            host.renderSeconds (0.2);
            checkSmoothAround (host, again, host.samples (0.03), name + " retrigger");
        }
    }
}

TEST_CASE ("Voice stealing is click-free", "[stability][clicks]")
{
    juce::ScopedJuceInitialiser_GUI gui;

    struct Case { int engine; std::map<juce::String, float> params; int voices; };
    const Case cases[] = {
        { analog, { { "model", 2.0f }, { "voices", 5.0f } }, 5 },   // PROPHET
        { tapes,  {}, 35 },
        { combo,  { { "model", 0.0f } }, 48 },
        { combo,  { { "model", 1.0f } }, 48 },
        { combo,  { { "model", 2.0f } }, 48 },
        { sine,   {}, 16 },
        { ems,    {}, 1 },    // mono: a new key takes over the voice
        { guitar, {}, 1 },
    };

    for (const auto& c : cases)
    {
        INFO (engineName (c.engine).toStdString() << " (model " << (c.params.count ("model") > 0 ? c.params.at ("model") : 0.0f) << ") with " << c.voices << " voices");

        // Every voice held, then one more key. With stealOldest false the oldest key is never
        // played, so the new key finds a free voice: the same new note without any stealing.
        // A steal is click-free when it is no rougher than that.
        const auto run = [&c] (bool stealOldest)
        {
            Host host;
            host.prepare (48000.0, 64);
            host.setEngine (0, c.engine, c.params);

            const int lowest = c.engine == tapes ? 43 : 36;
            for (int i = stealOldest ? 0 : 1; i < c.voices; ++i)
                host.noteOn (i * 4, lowest + i);
            host.renderSeconds (0.4);

            const auto event = host.now() + 9;
            host.noteOn (event, lowest + c.voices + 1);
            host.renderSeconds (0.2);
            return host.roughness (event - 8, event + host.samples (0.03));
        };

        const float stolen = run (true);
        const float free = run (false);
        INFO ("roughness when stealing " << stolen << ", with a free voice " << free);
        CHECK (stolen <= free * 1.25f + 0.01f);
    }
}

TEST_CASE ("Switching engines, layers and presets is click-free", "[stability][clicks]")
{
    juce::ScopedJuceInitialiser_GUI gui;

    for (int engine = 0; engine < numEngines; ++engine)
    {
        const auto name = engineName (engine);
        INFO (name.toStdString());

        // Engine change while notes sound.
        {
            auto host = makeClickHost (engine);
            holdNotes (host, engine);
            const auto event = host.now();
            host.setLayer (0, "engine", (float) ((engine + 1) % numEngines));
            host.renderSeconds (0.1);
            checkSmoothAround (host, event, host.samples (0.03), name + " engine switch");
        }

        // Layer switched off while notes sound, then on again.
        {
            auto host = makeClickHost (engine);
            holdNotes (host, engine);
            const auto off = host.now();
            host.setLayer (0, "enabled", 0.0f);
            host.renderSeconds (0.05);
            checkSmoothAround (host, off, host.samples (0.03), name + " layer off");
            CHECK (host.peak (host.now() - host.samples (0.02), host.now()) == 0.0f);

            host.setLayer (0, "enabled", 1.0f);
            host.renderSeconds (0.05);
        }

        // Preset change while notes sound: fade out, swap, fade back in.
        {
            auto host = makeClickHost (engine);
            host.allEffectsOn();
            holdNotes (host, engine);
            const auto event = host.now();
            auto& presets = host.processor->getPresetManager();
            REQUIRE (presets.load (engine % (int) presets.getEntries().size()));

            host.renderSeconds (0.02); // fades out
            host.processor->servicePendingStateChange(); // the timer would do this
            host.renderSeconds (0.1);

            checkSmoothAround (host, event, host.samples (0.1), name + " preset change");
            CHECK (host.processor->getState().state.getProperty ("preset_name").toString().isNotEmpty());
        }
    }
}

TEST_CASE ("A preset load applies at once when no audio is running", "[stability]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PluginProcessor processor; // never prepared
    auto& presets = processor.getPresetManager();
    REQUIRE (presets.load (1));
    CHECK (processor.getState().state.getProperty ("preset_name").toString() == presets.getEntries()[1].name);
}

//==============================================================================
TEST_CASE ("CPU: two layers at full polyphony", "[.][benchmark]")
{
    juce::ScopedJuceInitialiser_GUI gui;

    struct Setup { juce::String name; int engine; std::map<juce::String, float> params; std::vector<int> notes; };

    const auto range = [] (int from, int count) { std::vector<int> n; for (int i = 0; i < count; ++i) n.push_back (from + i); return n; };

    std::map<juce::String, float> allStops;
    for (const auto* key : { "lwFlute", "lwHarpsichord", "lwVibraharp", "lwGuitar", "lwMusicBox", "solViolin", "solViola", "solCello", "solBass" })
        allStops[key] = 1.0f;
    for (int i = 1; i <= 9; ++i)
        allStops["drawbar" + juce::String (i)] = 8.0f;
    allStops["percOn"] = 1.0f;

    const auto withModel = [] (std::map<juce::String, float> p, float model) { p["model"] = model; return p; };

    const std::vector<Setup> setups {
        { "Sine x16",                sine,   {}, range (48, 16) },
        { "Analog MINI",             analog, { { "model", 0.0f } }, { 60 } },
        { "Analog ARP",              analog, { { "model", 1.0f } }, { 60 } },
        { "Analog PROPHET x10",      analog, { { "model", 2.0f }, { "voices", 10.0f } }, range (48, 10) },
        { "Analog PROPHET unison",   analog, { { "model", 2.0f }, { "voices", 10.0f }, { "unison", 1.0f } }, { 48 } },
        { "EMS",                     ems,    {}, { 48 } },
        { "Tapes x35",               tapes,  {}, range (43, 35) },
        { "Tapes 8 Choir x35",       tapes,  { { "voice", 6.0f } }, range (43, 35) },
        { "Combo LOWREY x48",        combo,  withModel (allStops, 0.0f), range (36, 48) },
        { "Combo SOLINA x48",        combo,  withModel (allStops, 1.0f), range (36, 48) },
        { "Combo ORGAN x48",         combo,  withModel (allStops, 2.0f), range (36, 48) },
        { "Guitar (all pedals)",     guitar, { { "bloom", 1.0f }, { "drive", 0.7f }, { "echoMix", 0.5f }, { "reverbMix", 0.5f } }, { 64 } },
        { "Rhythm Box (pattern)",    rhythm, { { "playMode", 2.0f }, { "gatedSend", 0.5f }, { "echoSend", 0.5f } }, {} },
    };

    constexpr double rate = 48000.0, seconds = 10.0;
    constexpr int block = 256;
    std::ostringstream table;
    table << "\nCPU, 48 kHz / 256 samples, both layers on the same engine, all 7 global effects on\n";
    table << std::left << std::setw (36) << "setup" << std::right << std::setw (6) << "% core" << "\n";

    std::vector<std::pair<juce::String, double>> results;

    const auto measure = [&] (const juce::String& label, const Setup& a, const Setup& b)
    {
        Host host;
        host.prepare (rate, block);
        host.setEngine (0, a.engine, a.params);
        host.setEngine (1, b.engine, b.params);
        host.allEffectsOn();

        for (const int note : a.notes)
            host.noteOn (0, note);
        for (const int note : b.notes)
            if (std::find (a.notes.begin(), a.notes.end(), note) == a.notes.end())
                host.noteOn (0, note);

        host.render (host.samples (0.5), false); // attack, allocation-free warm-up

        const auto start = std::chrono::steady_clock::now();
        host.render (host.samples (seconds), false);
        const double elapsed = std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count();
        const double percent = elapsed / seconds * 100.0;

        table << std::left << std::setw (36) << label.toStdString() << std::right << std::fixed << std::setprecision (1) << std::setw (6) << percent << "\n";
        results.push_back ({ label, percent });
    };

    for (const auto& s : setups)
        measure (s.name + " + same", s, s);

    measure ("Combo SOLINA x48 + Tapes x35", setups[9], setups[6]);
    measure ("Analog PROPHET x10 + Tapes x35", setups[3], setups[6]);

    std::cout << table.str() << std::endl;

    // Budget: one instance at full load must leave plenty of headroom on a CI runner.
    for (const auto& [label, percent] : results)
    {
        INFO (label.toStdString() << ": " << percent << "% of one core");
        CHECK (percent < 35.0);
    }
}
