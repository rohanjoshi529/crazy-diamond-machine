#pragma once

#include "EnginePanel.h"

namespace CrazyDiamondMachine
{
    /** Bottom strip with the global effects in signal order, each a rack unit with an in/out lamp. */
    class FxStrip final : public EnginePanel
    {
    public:
        explicit FxStrip (juce::AudioProcessorValueTreeState&);

        static constexpr int preferredHeight = 172;

    protected:
        int getContentHeight() const override;
        void layoutContent (juce::Rectangle<int>) override;
        void paintBackground (juce::Graphics&) override;

    private:
        Section* unit (const juce::String& title, const juce::String& effect, std::initializer_list<juce::Component*> controls, int columns);

        std::vector<Section*> units;
    };
}
