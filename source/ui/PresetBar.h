#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "presets/PresetManager.h"
#include "VintageLookAndFeel.h"

namespace CrazyDiamondMachine
{
    /** Preset browser: category, preset list, previous / next, save, load, and the description. */
    class PresetBar final : public juce::Component, private juce::Timer
    {
    public:
        explicit PresetBar (PresetManager& manager);
        ~PresetBar() override;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        void timerCallback() override;
        void refresh();
        juce::String selectedCategory() const;
        void showSaveDialog();
        void showLoadDialog();

        PresetManager& presets;

        juce::ComboBox categoryBox, presetBox;
        juce::TextButton previousButton { "<" }, nextButton { ">" }, saveButton { "Save..." }, loadButton { "Load..." };
        juce::Label description;
        std::unique_ptr<juce::FileChooser> chooser;

        std::vector<int> listed;      // entry index of each presetBox item (item id = position + 1)
        juce::String shownName;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBar)
    };
}
