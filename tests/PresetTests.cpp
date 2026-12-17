#include <catch2/catch_test_macros.hpp>
#include <juce_audio_processors/juce_audio_processors.h>
#include "ParameterLayout.h"
#include "presets/FactoryPresets.h"
#include "presets/PresetManager.h"
#include <cmath>
#include <set>

using namespace CrazyDiamondMachine;

namespace
{
    /** A bare processor with the plugin's real parameter layout and state type. */
    struct TestProcessor final : juce::AudioProcessor
    {
        TestProcessor()
            : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
              apvts (*this, nullptr, "CrazyDiamondMachineState", createParameterLayout())
        {
        }

        const juce::String getName() const override { return "Test"; }
        void prepareToPlay (double, int) override {}
        void releaseResources() override {}
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
        using AudioProcessor::processBlock;
        double getTailLengthSeconds() const override { return 0.0; }
        bool acceptsMidi() const override { return true; }
        bool producesMidi() const override { return false; }
        juce::AudioProcessorEditor* createEditor() override { return nullptr; }
        bool hasEditor() const override { return false; }
        int getNumPrograms() override { return 1; }
        int getCurrentProgram() override { return 0; }
        void setCurrentProgram (int) override {}
        const juce::String getProgramName (int) override { return {}; }
        void changeProgramName (int, const juce::String&) override {}
        void getStateInformation (juce::MemoryBlock&) override {}
        void setStateInformation (const void*, int) override {}

        juce::AudioProcessorValueTreeState apvts;
    };

    struct Rig
    {
        juce::ScopedJuceInitialiser_GUI gui; // APVTS needs a message manager
        juce::File folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                .getChildFile ("cdm-preset-tests-" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
        TestProcessor processor;
        int restoredCalls = 0;
        PresetManager presets { processor.apvts, [this] { ++restoredCalls; }, folder };

        ~Rig() { folder.deleteRecursively(); }

        juce::RangedAudioParameter& param (const juce::String& id)
        {
            auto* p = processor.apvts.getParameter (id);
            INFO ("parameter " << id);
            REQUIRE (p != nullptr);
            return *p;
        }

        float value (const juce::String& id) { auto& p = param (id); return p.convertFrom0to1 (p.getValue()); }

        void setValue (const juce::String& id, float v) { auto& p = param (id); p.setValueNotifyingHost (p.convertTo0to1 (v)); }

        int indexOf (const juce::String& name)
        {
            const auto& e = presets.getEntries();
            for (int i = 0; i < (int) e.size(); ++i)
                if (e[(size_t) i].name == name)
                    return i;
            return -1;
        }

        /** Every parameter matches the preset (or its default where the preset is silent). */
        void requireMatches (const std::map<juce::String, float>& values)
        {
            for (auto* p : processor.getParameters())
            {
                auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p);
                REQUIRE (ranged != nullptr);
                const auto found = values.find (ranged->getParameterID());
                const float expected = found != values.end()
                                           ? ranged->convertTo0to1 (ranged->getNormalisableRange().snapToLegalValue (found->second))
                                           : ranged->getDefaultValue();
                INFO ("parameter " << ranged->getParameterID());
                REQUIRE (std::abs (ranged->getValue() - expected) < 1.0e-4f);
            }
        }
    };
}

TEST_CASE ("Presets: the factory list has every requested preset", "[presets]")
{
    const auto& presets = Presets::getFactoryPresets();
    const auto categories = Presets::getFactoryCategories();

    const char* required[] = {
        "Shine On Minimoog Lead", "Shine On Solina Pad", "Gilmour Shine On Guitar", "Wish You Were Here Guitar",
        "Welcome to the Machine", "On the Run", "Any Colour EMS Lead", "Have a Cigar Synth", "Echoes Ping",
        "Julia Dream Flute",
        "Watcher of the Skies Intro", "Firth of Fifth Strings", "Firth of Fifth Solo", "Cinema Show Lead",
        "Afterglow Choir", "Salmacis Strings", "Mama Pad", "Mama Rhythm Box", "Home by the Sea Arp",
        "Second Home by the Sea Lead",
        "Lucy in the Sky Lowrey", "Strawberry Fields Flute",
    };

    std::set<juce::String> names;
    std::map<juce::String, int> perCategory;
    for (const auto& p : presets)
    {
        INFO ("preset " << p.name);
        REQUIRE (names.insert (p.name).second);              // unique names
        REQUIRE (categories.contains (p.category));
        REQUIRE (juce::String (p.description).length() > 60); // a real description
        ++perCategory[p.category];
    }

    for (const auto* name : required)
    {
        INFO ("missing " << name);
        REQUIRE (names.count (name) == 1);
    }

    REQUIRE (perCategory["Pink Floyd"] == 10);
    REQUIRE (perCategory["Genesis"] == 10);
    REQUIRE (perCategory["Beatles"] == 2);
    REQUIRE (perCategory["General"] == 8);
}

TEST_CASE ("Presets: every factory value names a real parameter and is in range", "[presets]")
{
    Rig rig;
    for (const auto& preset : Presets::getFactoryPresets())
    {
        for (const auto& [id, v] : Presets::buildFactoryPreset (preset))
        {
            INFO ("preset " << preset.name << ", parameter " << id << " = " << v);
            auto* p = rig.processor.apvts.getParameter (id);
            REQUIRE (p != nullptr);

            const auto range = p->getNormalisableRange();
            REQUIRE (v >= range.start - 1.0e-4f);
            REQUIRE (v <= range.end + 1.0e-4f);

            const bool stepped = dynamic_cast<juce::AudioParameterChoice*> (p) != nullptr
                              || dynamic_cast<juce::AudioParameterInt*> (p) != nullptr
                              || dynamic_cast<juce::AudioParameterBool*> (p) != nullptr;
            if (stepped)
                REQUIRE (v == std::round (v));
        }
    }
}

TEST_CASE ("Presets: loading each factory preset sets it exactly and resets everything else", "[presets]")
{
    Rig rig;
    const auto& factory = Presets::getFactoryPresets();

    for (const auto& preset : factory)
    {
        // Leave something behind that the preset must clear.
        rig.setValue ("fx_phaser_bypass", 0.0f);
        rig.setValue ("layer2_enabled", 1.0f);
        rig.processor.apvts.state.setProperty ("layer1_tapes_folder", "C:/somewhere", nullptr);

        const int index = rig.indexOf (preset.name);
        REQUIRE (index >= 0);
        REQUIRE (rig.presets.load (index));

        INFO ("preset " << preset.name);
        rig.requireMatches (Presets::buildFactoryPreset (preset));
        REQUIRE (rig.presets.getCurrentName() == juce::String (preset.name));
        REQUIRE (rig.presets.getCurrentIndex() == index);
        REQUIRE (! rig.processor.apvts.state.hasProperty ("layer1_tapes_folder"));
        REQUIRE (rig.value ("layer1_enabled") == 1.0f);
    }

    REQUIRE (rig.restoredCalls == (int) factory.size());
}

TEST_CASE ("Presets: engines are the ones the names promise", "[presets]")
{
    Rig rig;
    auto engineOf = [&rig] (const char* name)
    {
        REQUIRE (rig.presets.load (rig.indexOf (name)));
        return (int) rig.value ("layer1_engine");
    };

    REQUIRE (engineOf ("Shine On Minimoog Lead") == Presets::Analog);
    REQUIRE (engineOf ("Shine On Solina Pad") == Presets::ComboKeys);
    REQUIRE (engineOf ("Gilmour Shine On Guitar") == Presets::Guitar);
    REQUIRE (engineOf ("On the Run") == Presets::Ems);
    REQUIRE (rig.value ("layer1_ems_seqOn") == 1.0f);
    REQUIRE (engineOf ("Julia Dream Flute") == Presets::Tapes);
    REQUIRE (engineOf ("Watcher of the Skies Intro") == Presets::Tapes);
    REQUIRE ((int) rig.value ("layer1_tp_voice") == 8); // MkII Strings+Brass
    REQUIRE (engineOf ("Firth of Fifth Solo") == Presets::Analog);
    REQUIRE (rig.value ("layer1_an_arpSoloist") == 1.0f);
    REQUIRE (engineOf ("Mama Pad") == Presets::Analog);
    REQUIRE ((int) rig.value ("layer1_an_model") == 2); // PROPHET
    REQUIRE (engineOf ("Mama Rhythm Box") == Presets::RhythmBox);
    REQUIRE ((int) rig.value ("layer1_rb_pattern") == 1);
    REQUIRE (rig.value ("layer1_rb_gatedSend") > 0.5f);
    REQUIRE (engineOf ("Lucy in the Sky Lowrey") == Presets::ComboKeys);
    REQUIRE ((int) rig.value ("layer1_ck_model") == 0); // LOWREY
    REQUIRE (engineOf ("Strawberry Fields Flute") == Presets::Tapes);
    REQUIRE ((int) rig.value ("layer1_tp_voice") == 3); // MkII Flute
    REQUIRE (engineOf ("Salmacis Strings") == Presets::Tapes);
    REQUIRE (rig.value ("layer2_enabled") == 1.0f);   // cello split
    REQUIRE ((int) rig.value ("layer2_keyHigh") == 59);
}

TEST_CASE ("Presets: a user preset saves as XML and loads back", "[presets]")
{
    Rig rig;
    REQUIRE (rig.presets.load (rig.indexOf ("Mama Pad")));
    rig.setValue ("layer1_an_cutoff", 1234.0f);
    rig.processor.apvts.state.setProperty ("layer1_tapes_folder", "C:/my samples", nullptr);

    const auto file = rig.presets.save ("My Dark Pad", "A tweaked Mama Pad");
    REQUIRE (file.existsAsFile());
    REQUIRE (file.getFileName() == "My Dark Pad.xml");

    auto xml = juce::XmlDocument::parse (file);
    REQUIRE (xml != nullptr);
    REQUIRE (xml->hasTagName (PresetManager::rootTag));
    REQUIRE (xml->getStringAttribute ("name") == "My Dark Pad");
    REQUIRE (xml->getStringAttribute ("description") == "A tweaked Mama Pad");

    REQUIRE (rig.presets.getCategories().contains (PresetManager::userCategory));
    const int userIndex = rig.indexOf ("My Dark Pad");
    REQUIRE (userIndex >= 0);
    REQUIRE (rig.presets.getEntries()[(size_t) userIndex].category == PresetManager::userCategory);
    REQUIRE (rig.presets.getEntries()[(size_t) userIndex].description == "A tweaked Mama Pad");

    // Something else entirely, then back.
    REQUIRE (rig.presets.load (rig.indexOf ("Fat Mini Bass")));
    REQUIRE (! rig.processor.apvts.state.hasProperty ("layer1_tapes_folder"));
    REQUIRE (std::abs (rig.value ("layer1_an_cutoff") - 380.0f) < 1.0f);

    REQUIRE (rig.presets.load (userIndex));
    REQUIRE (std::abs (rig.value ("layer1_an_cutoff") - 1234.0f) < 1.0f);
    REQUIRE ((int) rig.value ("layer1_an_model") == 2);
    REQUIRE (rig.processor.apvts.state.getProperty ("layer1_tapes_folder").toString() == "C:/my samples");
    REQUIRE (rig.presets.getCurrentName() == "My Dark Pad");
    REQUIRE (rig.presets.getCurrentIndex() == userIndex);

    // A fresh manager finds it in the folder.
    PresetManager again { rig.processor.apvts, [] {}, rig.folder };
    REQUIRE (again.getEntriesIn (PresetManager::userCategory).size() == 1);
}

TEST_CASE ("Presets: files that are not presets are refused", "[presets]")
{
    Rig rig;
    REQUIRE (rig.folder.createDirectory());
    const auto bad = rig.folder.getChildFile ("bad.xml");
    REQUIRE (bad.replaceWithText ("<Something><Else/></Something>"));
    REQUIRE (! rig.presets.loadFile (bad));

    rig.presets.rescan();
    REQUIRE (rig.presets.getEntriesIn (PresetManager::userCategory).empty());
}

TEST_CASE ("Presets: next and previous browse within a category and wrap", "[presets]")
{
    Rig rig;
    const auto beatles = rig.presets.getEntriesIn ("Beatles");
    REQUIRE (beatles.size() == 2);

    REQUIRE (rig.presets.load (beatles[0]));
    REQUIRE (rig.presets.next ("Beatles") == beatles[1]);
    REQUIRE (rig.presets.next ("Beatles") == beatles[0]);     // wraps
    REQUIRE (rig.presets.previous ("Beatles") == beatles[1]); // wraps back

    // Across everything, "next" from the last preset wraps to the first.
    const auto all = rig.presets.getEntriesIn ({});
    REQUIRE (rig.presets.load (all.back()));
    REQUIRE (rig.presets.next() == all.front());
    REQUIRE (rig.presets.previous() == all.back());

    // From a category the current preset is not in, next starts at its first preset.
    const auto genesis = rig.presets.getEntriesIn ("Genesis");
    REQUIRE (rig.presets.next ("Genesis") == genesis.front());
}
