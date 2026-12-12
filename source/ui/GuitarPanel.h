#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "EngineParamsPanel.h"

namespace CrazyDiamondMachine
{
    /** Guitar page: sub-preset buttons plus the knob grid. */
    class GuitarPanel final : public juce::Component
    {
    public:
        GuitarPanel (juce::AudioProcessorValueTreeState& state, int layerIndex);

        int getHeightForWidth (int width) const;
        void resized() override;

    private:
        juce::TextButton shineOnButton { "Shine On" };
        juce::TextButton wywhButton { "Wish You Were Here" };
        juce::Label hint;
        EngineParamsPanel params;

        static constexpr int headerHeight = 44;
    };
}
