#pragma once

#include "EnginePanel.h"
#include "engines/TapesEngine.h"

namespace CrazyDiamondMachine
{
    /** Tapes page: cream and brown, a tab per tape set, tape controls and the sample-folder loader. */
    class TapesPanel final : public EnginePanel, private juce::Timer
    {
    public:
        /** engine may be null (no sample loading, e.g. in tests). */
        TapesPanel (juce::AudioProcessorValueTreeState&, int layerIndex, TapesEngine* engine);
        ~TapesPanel() override;

    protected:
        int getContentHeight() const override;
        void layoutContent (juce::Rectangle<int>) override;
        void paintBackground (juce::Graphics&) override;

    private:
        void timerCallback() override;
        void chooseFolder();

        TapesEngine* engine;
        ChoiceButtons* voiceTabs = nullptr;
        ChoiceButtons* source = nullptr;
        Section *voiceSection = nullptr, *tapeSection = nullptr, *samplesSection = nullptr;

        juce::TextButton loadButton { "Load Sample Folder..." };
        juce::TextButton clearButton { "Clear" };
        juce::Label statusLabel, folderLabel, helpLabel;
        std::unique_ptr<juce::FileChooser> chooser;

        juce::Rectangle<int> reelArea, tabsArea;

        static constexpr int tabsHeight = 40, reelWidth = 250, samplesHeight = 120;
    };
}
