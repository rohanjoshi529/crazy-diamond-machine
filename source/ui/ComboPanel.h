#pragma once

#include "EnginePanel.h"

namespace CrazyDiamondMachine
{
    /** Combo Keys page: organ stop tabs for the Lowrey and Solina voices, drawbars for the combo organ. */
    class ComboPanel final : public EnginePanel
    {
    public:
        ComboPanel (juce::AudioProcessorValueTreeState&, int layerIndex);

    protected:
        int getContentHeight() const override;
        void layoutContent (juce::Rectangle<int>) override;
        void paintBackground (juce::Graphics&) override;

    private:
        AmountToggle* stopTab (const juce::String& key, const juce::String& caption, juce::Colour);
        void showModel (int);

        ChoiceButtons* model = nullptr;
        Section *lowrey = nullptr, *solina = nullptr, *output = nullptr, *organ = nullptr;
        juce::Rectangle<int> header;

        static constexpr int headerHeight = 50, organHeight = 224;
    };
}
