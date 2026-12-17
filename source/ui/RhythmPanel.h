#pragma once

#include "EnginePanel.h"

namespace CrazyDiamondMachine
{
    /** Rhythm Box page: pattern and send controls, then the 8 x 16 step grid with each voice's level, tune and decay. */
    class RhythmPanel final : public EnginePanel
    {
    public:
        RhythmPanel (juce::AudioProcessorValueTreeState&, int layerIndex);

    protected:
        int getContentHeight() const override;
        void layoutContent (juce::Rectangle<int>) override;
        void paintBackground (juce::Graphics&) override;

    private:
        Section *pattern = nullptr, *gated = nullptr, *echo = nullptr, *output = nullptr, *grid = nullptr;
        juce::TextButton mamaButton { "Mama-Style Setup" };
        juce::TextButton copyButton { "Copy Pattern to User" };
        juce::Label hint;
        juce::Rectangle<int> header;

        static constexpr int headerHeight = 36, rowHeight = 30, numberHeight = 18, labelWidth = 92, knobColumn = 34;
        static int gridHeight();
    };
}
