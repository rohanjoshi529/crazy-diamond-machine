#pragma once

#include "EnginePanel.h"

namespace CrazyDiamondMachine
{
    /** Analog engine page: walnut cheeks, aluminium face, controls grouped like a classic monosynth front panel. */
    class AnalogPanel final : public EnginePanel
    {
    public:
        AnalogPanel (juce::AudioProcessorValueTreeState&, int layerIndex);

    protected:
        int getContentHeight() const override;
        void layoutContent (juce::Rectangle<int>) override;
        void paintBackground (juce::Graphics&) override;

    private:
        ChoiceButtons* model = nullptr;
        Section *controllers = nullptr, *oscillators = nullptr, *mixer = nullptr, *modifiers = nullptr, *output = nullptr;
        Section *modulation = nullptr, *polyMod = nullptr, *performance = nullptr;
        juce::Rectangle<int> header;

        static constexpr int headerHeight = 36, cheek = 14;
    };
}
