#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/MainView.h"

namespace CrazyDiamondMachine
{
    /**
        The plugin window: the vintage MainView, scaled as a whole from 75% to 200% (drag the
        corner or pick a size in the top bar). The scale is saved with the project.
    */
    class PluginEditor final : public juce::AudioProcessorEditor
    {
    public:
        explicit PluginEditor (PluginProcessor&);
        ~PluginEditor() override;

        void paint (juce::Graphics&) override;
        void resized() override;

        /** Resizes the window to this scale of the design size (clamped to 75%-200%). */
        void setScale (float scale);

        /** State property holding the window scale. */
        static constexpr const char* scaleProperty = "ui_scale";

    private:
        PluginProcessor& pluginProcessor;
        VintageLookAndFeel lnf { Themes::main() }; // tooltips and the resize corner
        MainView view;
        juce::TooltipWindow tooltipWindow { this, 600 };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
    };
}
