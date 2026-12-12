#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/EngineParamsPanel.h"
#include "ui/EmsPanel.h"
#include "ui/TapesPanel.h"
#include "engines/ComboKeysEngine.h"
#include "ui/GuitarPanel.h"

namespace CrazyDiamondMachine
{
    /** Controls for one layer slot: on/off, engine, volume, pan, key range. */
    class LayerPanel final : public juce::Component
    {
    public:
        LayerPanel (juce::AudioProcessorValueTreeState& state, int layerIndex);

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
        using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
        using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

        struct LabelledSlider
        {
            juce::Slider slider;
            juce::Label label;
        };

        void setUpSlider (LabelledSlider&, const juce::String& name);

        const int index;
        juce::ToggleButton enabledButton { "On" };
        juce::ComboBox engineBox;
        LabelledSlider volume, pan, keyLow, keyHigh;

        std::unique_ptr<ButtonAttachment> enabledAttachment;
        std::unique_ptr<ComboAttachment> engineAttachment;
        std::unique_ptr<SliderAttachment> volumeAttachment, panAttachment, keyLowAttachment, keyHighAttachment;
    };

    class PluginEditor final : public juce::AudioProcessorEditor
    {
    public:
        explicit PluginEditor (PluginProcessor&);
        ~PluginEditor() override;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        PluginProcessor& pluginProcessor;

        juce::Label titleLabel;
        juce::TextButton aboutButton { "About" };
        juce::Slider masterSlider;
        juce::Label masterLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;
        std::array<std::unique_ptr<LayerPanel>, PluginProcessor::numLayers> layerPanels;

        juce::TabbedComponent engineTabs { juce::TabbedButtonBar::TabsAtTop };
        std::array<EngineParamsPanel*, PluginProcessor::numLayers> engineParamPanels {}; // owned by engineTabs
        std::array<EmsPanel*, PluginProcessor::numLayers> emsPanels {};                   // owned by engineTabs
        std::array<TapesPanel*, PluginProcessor::numLayers> tapesPanels {};               // owned by engineTabs
        std::array<EngineParamsPanel*, PluginProcessor::numLayers> comboPanels {};        // owned by engineTabs
        std::array<GuitarPanel*, PluginProcessor::numLayers> guitarPanels {};             // owned by engineTabs

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
    };
}
