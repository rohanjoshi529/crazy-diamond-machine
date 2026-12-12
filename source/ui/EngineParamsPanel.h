#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>

namespace CrazyDiamondMachine
{
    /**
        Auto-generated grid of controls for every parameter whose ID starts with a prefix
        (e.g. "layer1_an_"). Choices become combo boxes, bools toggles, the rest knobs.
        Controls appear in parameter-registration order.
    */
    class EngineParamsPanel final : public juce::Component
    {
    public:
        EngineParamsPanel (juce::AudioProcessorValueTreeState& state, const juce::String& idPrefix,
                           const juce::String& namePrefixToStrip,
                           const juce::StringArray& excludeIdSubstrings = {});
        ~EngineParamsPanel() override;

        int getHeightForWidth (int width) const;
        void resized() override;

    private:
        class Cell;
        std::vector<std::unique_ptr<Cell>> cells;

        static constexpr int cellWidth = 92;
        static constexpr int cellHeight = 100;
    };
}
