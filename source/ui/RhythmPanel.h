#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "EngineParamsPanel.h"
#include <array>
#include <memory>
#include <vector>

namespace CrazyDiamondMachine
{
    /** Rhythm Box page: setup buttons, the 8 x 16 user-pattern grid, and the knobs. */
    class RhythmPanel final : public juce::Component
    {
    public:
        RhythmPanel (juce::AudioProcessorValueTreeState& state, int layerIndex);
        ~RhythmPanel() override;

        int getHeightForWidth (int width) const;
        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        juce::TextButton mamaButton { "Mama-Style Setup" };
        juce::TextButton copyButton { "Copy Pattern to User" };
        juce::Label hint;

        std::vector<std::unique_ptr<juce::Label>> rowLabels;
        std::vector<std::unique_ptr<juce::ToggleButton>> steps;
        std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> stepAttachments;

        EngineParamsPanel params;

        static constexpr int headerHeight = 40;
        static constexpr int rowHeight = 22;
        static constexpr int labelWidth = 90;
        int gridHeight() const;
    };
}
