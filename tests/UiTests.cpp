#include <catch2/catch_test_macros.hpp>
#include <juce_audio_processors/juce_audio_processors.h>
#include "ParameterLayout.h"
#include "engines/EngineRegistry.h"
#include "layers/Layer.h"
#include "presets/PresetManager.h"
#include "ui/EmsPanel.h"
#include "ui/MainView.h"
#include <set>
#include <typeinfo>

using namespace CrazyDiamondMachine;

namespace
{
    /** A bare processor with the plugin's real parameter layout and state type. */
    struct UiTestProcessor final : juce::AudioProcessor
    {
        UiTestProcessor()
            : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
              apvts (*this, nullptr, "CrazyDiamondMachineState", createParameterLayout())
        {
        }

        const juce::String getName() const override { return "UiTest"; }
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

    bool isInteractive (juce::Component& c)
    {
        if (dynamic_cast<juce::Button*> (&c) != nullptr)
            return dynamic_cast<juce::ScrollBar*> (c.getParentComponent()) == nullptr; // scrollbar arrows need no tooltip

        return dynamic_cast<juce::Slider*> (&c) != nullptr || dynamic_cast<juce::ComboBox*> (&c) != nullptr
            || dynamic_cast<ParamSwitch*> (&c) != nullptr || dynamic_cast<ChoiceButtons*> (&c) != nullptr
            || dynamic_cast<AmountToggle*> (&c) != nullptr || dynamic_cast<Drawbar*> (&c) != nullptr
            || dynamic_cast<JoystickPad*> (&c) != nullptr || dynamic_cast<LayerSelector*> (&c) != nullptr;
    }

    void collectInteractive (juce::Component& root, std::vector<juce::Component*>& out)
    {
        for (auto* child : root.getChildren())
        {
            if (isInteractive (*child))
                out.push_back (child);
            collectInteractive (*child, out);
        }
    }

    juce::String describe (juce::Component& c)
    {
        juce::String path;
        for (auto* p = &c; p != nullptr; p = p->getParentComponent())
            path = juce::String (typeid (*p).name()) + (path.isEmpty() ? "" : " > ") + path;
        return path;
    }

    /** Software rendering, so the test needs no GPU. */
    juce::Image render (juce::Component& c, float scale = 1.0f)
    {
        juce::Image image (juce::Image::ARGB, juce::roundToInt ((float) c.getWidth() * scale), juce::roundToInt ((float) c.getHeight() * scale),
                           true, juce::SoftwareImageType());
        juce::Graphics g (image);
        g.addTransform (juce::AffineTransform::scale (scale));
        c.paintEntireComponent (g, false);
        return image;
    }

    int distinctColours (const juce::Image& image)
    {
        std::set<juce::uint32> colours;
        for (int y = 0; y < image.getHeight(); y += 7)
            for (int x = 0; x < image.getWidth(); x += 7)
                colours.insert (image.getPixelAt (x, y).getARGB());
        return (int) colours.size();
    }

    void save (const juce::Image& image, const juce::String& name)
    {
        // Picked up by CI as the "UI-Screenshots" artifact.
        const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile ("ui-screenshots");
        dir.createDirectory();
        const auto file = dir.getChildFile (name + ".png");
        file.deleteFile();
        juce::FileOutputStream out (file);
        if (out.openedOk())
            juce::PNGImageFormat().writeImageToStream (image, out);
    }

    struct UiRig
    {
        juce::ScopedJuceInitialiser_GUI gui;
        juce::File folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                .getChildFile ("cdm-ui-tests-" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
        UiTestProcessor processor;
        PresetManager presets { processor.apvts, [] {}, folder };
        MainView view { processor.apvts, presets, [] (int) -> TapesEngine* { return nullptr; } };

        UiRig() { view.setBounds (0, 0, MainView::baseWidth, MainView::baseHeight); }
        ~UiRig() { folder.deleteRecursively(); }

        void showEngine (int layer, int engine)
        {
            auto* p = processor.apvts.getParameter (LayerParamIDs::engine (layer));
            REQUIRE (p != nullptr);
            p->setValueNotifyingHost (p->convertTo0to1 ((float) engine));
            view.selectLayer (layer);
            view.syncToState();
        }
    };
}

TEST_CASE ("Every parameter has a control in the vintage UI", "[ui]")
{
    UiRig rig;
    const auto& panels = rig.view.getAllPanels();
    REQUIRE (panels.size() == (size_t) (layerCount * EngineRegistry::getEngineNames().size() + 1));

    juce::StringArray prefixes;
    for (auto* panel : panels)
    {
        INFO ("panel " << panel->getParameterPrefix() << " shows these only in its fallback section: "
                       << panel->getUnplacedParameterIDs().joinIntoString (", "));
        CHECK (panel->getUnplacedParameterIDs().isEmpty());
        prefixes.add (panel->getParameterPrefix());
    }

    // Anything outside the engine panels and effects is on the layer strips or the top bar.
    juce::StringArray others;
    others.add (ParamIDs::masterVolume);
    for (int i = 0; i < layerCount; ++i)
        for (const auto& id : { LayerParamIDs::enabled (i), LayerParamIDs::engine (i), LayerParamIDs::volume (i), LayerParamIDs::pan (i),
                                LayerParamIDs::keyLow (i), LayerParamIDs::keyHigh (i) })
            others.add (id);

    for (auto* p : rig.processor.getParameters())
    {
        const auto id = dynamic_cast<juce::RangedAudioParameter*> (p)->paramID;
        bool covered = others.contains (id);
        for (const auto& prefix : prefixes)
            covered = covered || id.startsWith (prefix);
        INFO ("parameter " << id);
        CHECK (covered);
    }
}

TEST_CASE ("Every control in the vintage UI has a tooltip", "[ui]")
{
    UiRig rig;
    std::vector<juce::Component*> controls;
    collectInteractive (rig.view, controls);
    for (auto* panel : rig.view.getAllPanels())
        collectInteractive (*panel, controls);

    REQUIRE (controls.size() > 800); // both layers' pages, effects, top bar

    for (auto* c : controls)
    {
        auto* client = dynamic_cast<juce::TooltipClient*> (c);
        INFO (describe (*c).toStdString());
        REQUIRE (client != nullptr);
        CHECK (client->getTooltip().trim().isNotEmpty());
    }
}

TEST_CASE ("Each engine page lays out inside its panel and renders", "[ui]")
{
    UiRig rig;
    const auto names = EngineRegistry::getEngineNames();
    const auto& panels = rig.view.getAllPanels();

    const auto checkLayout = [] (EnginePanel& panel)
    {
        REQUIRE (panel.getWidth() > 0);
        REQUIRE (panel.getHeight() > 0);

        std::vector<juce::Component*> sections;
        for (auto* child : panel.getChildren())
            if (child->isVisible() && dynamic_cast<Section*> (child) != nullptr)
                sections.push_back (child);

        for (size_t i = 0; i < sections.size(); ++i)
        {
            INFO ("section " << dynamic_cast<Section*> (sections[i])->title << " at " << sections[i]->getBounds().toString());
            CHECK (panel.getLocalBounds().contains (sections[i]->getBounds()));
            for (size_t j = i + 1; j < sections.size(); ++j)
            {
                INFO ("overlaps " << dynamic_cast<Section*> (sections[j])->title << " at " << sections[j]->getBounds().toString());
                CHECK (! sections[i]->getBounds().intersects (sections[j]->getBounds()));
            }
        }

        std::vector<juce::Component*> controls;
        collectInteractive (panel, controls);
        for (auto* c : controls)
        {
            INFO (describe (*c).toStdString() << " at " << c->getBounds().toString());
            CHECK (c->getWidth() > 0);
            CHECK (c->getHeight() > 0);
            if (auto* parent = c->getParentComponent())
                CHECK (parent->getLocalBounds().contains (c->getBounds()));
        }
    };

    for (int engine = 0; engine < names.size(); ++engine)
    {
        INFO ("engine " << names[engine]);
        rig.showEngine (0, engine);

        auto& panel = *panels[(size_t) engine];
        REQUIRE (panel.getParentComponent() != nullptr); // shown in the layer page
        checkLayout (panel);

        const auto image = render (rig.view);
        CHECK (image.getWidth() == MainView::baseWidth);
        CHECK (distinctColours (image) > 50);
        save (image, juce::String (engine + 1) + "-" + names[engine].toLowerCase().replaceCharacter (' ', '-'));

        // The full page, scrolled area included.
        save (render (panel), juce::String (engine + 1) + "-" + names[engine].toLowerCase().replaceCharacter (' ', '-') + "-page");
    }

    checkLayout (*panels.back()); // effects strip

    // Layer B and the largest window size render too.
    rig.showEngine (1, 1);
    const auto big = render (rig.view, MainView::maxScale);
    CHECK (big.getWidth() == juce::roundToInt ((float) MainView::baseWidth * MainView::maxScale));
    CHECK (distinctColours (big) > 50);
    save (big, "layer-b-analog-200-percent");
    save (render (rig.view, MainView::minScale), "layer-b-analog-75-percent");
}
