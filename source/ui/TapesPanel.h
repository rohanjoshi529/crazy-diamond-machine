#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "engines/TapesEngine.h"
#include "EngineParamsPanel.h"
#include <memory>

namespace CrazyDiamondMachine
{
    /** Tapes page: knob grid plus the sample-folder loader controls. */
    class TapesPanel final : public juce::Component, private juce::Timer
    {
    public:
        TapesPanel (juce::AudioProcessorValueTreeState& state, int layerIndex, TapesEngine* engine);
        ~TapesPanel() override;

        int getHeightForWidth (int width) const;
        void resized() override;

    private:
        void timerCallback() override;
        void chooseFolder();

        TapesEngine* engine;
        juce::TextButton loadButton { "Load Sample Folder..." };
        juce::TextButton clearButton { "Clear" };
        juce::Label statusLabel, folderLabel, helpLabel;
        std::unique_ptr<juce::FileChooser> chooser;
        EngineParamsPanel params;

        static constexpr int headerHeight = 84;
    };
}
