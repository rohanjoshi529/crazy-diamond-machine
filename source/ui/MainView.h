#pragma once

#include "EnginePanel.h"
#include "FxStrip.h"
#include "LayerEnginePage.h"
#include "PresetBar.h"
#include "ParameterLayout.h"
#include "engines/TapesEngine.h"
#include <array>
#include <atomic>

namespace CrazyDiamondMachine
{
    /** Layer A / B buttons: choose which layer the page below shows. The lamps show which layers are on. */
    class LayerSelector final : public juce::Component, public juce::TooltipClient, private juce::Timer
    {
    public:
        explicit LayerSelector (juce::AudioProcessorValueTreeState&);
        ~LayerSelector() override;

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        juce::String getTooltip() override;

        void setSelected (int);
        int getSelected() const noexcept { return selected; }
        std::function<void (int)> onSelect;

        static juce::String letter (int layerIndex);

    private:
        void timerCallback() override;
        juce::Rectangle<float> buttonBounds (int) const;
        int indexAt (juce::Point<float>) const;
        juce::String engineName (int layerIndex) const;

        std::array<std::atomic<float>*, layerCount> enabled {}, engine {};
        std::array<int, layerCount> shownEnabled {}, shownEngine {};
        juce::StringArray engineNames;
        int selected = 0, hovered = -1;
    };

    /** The selected layer's own controls: on/off, engine, volume, pan and key range. */
    class LayerStrip final : public juce::Component
    {
    public:
        LayerStrip (juce::AudioProcessorValueTreeState&, int layerIndex);

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        const int index;
        std::unique_ptr<ParamSwitch> power;
        std::unique_ptr<ChoiceButtons> engine;
        std::unique_ptr<Knob> volume, pan, keyLow, keyHigh;
    };

    /** Logo, preset browser, layer A/B selectors, master volume, window size and About. */
    class TopBar final : public juce::Component
    {
    public:
        TopBar (juce::AudioProcessorValueTreeState&, PresetManager&);

        void paint (juce::Graphics&) override;
        void resized() override;

        void showScale (float scale);
        LayerSelector& getLayerSelector() noexcept { return layers; }
        std::function<void (float)> onScaleChosen;

    private:
        PresetBar presetBar;
        LayerSelector layers;
        std::unique_ptr<Knob> master;
        juce::ComboBox scaleBox;
        juce::TextButton aboutButton { "About" };
    };

    /**
        The whole plugin window at its design size (baseWidth x baseHeight). The editor scales
        it with a transform, so every panel is laid out once in fixed units.
    */
    class MainView final : public juce::Component
    {
    public:
        /** tapesEngineFor gives the Tapes engine of a layer for sample loading (may return null). */
        MainView (juce::AudioProcessorValueTreeState&, PresetManager&, std::function<TapesEngine* (int)> tapesEngineFor);
        ~MainView() override;

        static constexpr int baseWidth = 1180, baseHeight = 880;
        static constexpr float minScale = 0.75f, maxScale = 2.0f;

        /** State property remembering which layer is shown (saved with the project). */
        static constexpr const char* selectedLayerProperty = "ui_layer";

        void selectLayer (int);
        int getSelectedLayer() const noexcept { return selected; }

        /** Shows each layer's selected engine page now (timers also do this for host changes). */
        void syncToState();
        void showScale (float scale);
        std::function<void (float)> onScaleChosen;

        /** Every engine panel of both layers plus the effects strip. */
        const std::vector<EnginePanel*>& getAllPanels() const noexcept { return panels; }

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        VintageLookAndFeel lnf { Themes::main() };
        juce::AudioProcessorValueTreeState& state;
        std::unique_ptr<TopBar> topBar;
        std::array<std::unique_ptr<LayerStrip>, layerCount> strips;
        std::array<std::unique_ptr<LayerEnginePage>, layerCount> pages;
        std::unique_ptr<FxStrip> effects;
        std::vector<EnginePanel*> panels;
        juce::Rectangle<int> engineArea;
        int selected = 0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainView)
    };
}
