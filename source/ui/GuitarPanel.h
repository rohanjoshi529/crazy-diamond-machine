#pragma once

#include "EnginePanel.h"

namespace CrazyDiamondMachine
{
    /** Guitar page laid out as a rig: amp head, the guitar itself, playing controls and a row of stompboxes. */
    class GuitarPanel final : public EnginePanel
    {
    public:
        GuitarPanel (juce::AudioProcessorValueTreeState&, int layerIndex);

    protected:
        int getContentHeight() const override;
        void layoutContent (juce::Rectangle<int>) override;
        void paintBackground (juce::Graphics&) override;

    private:
        Section* pedal (const juce::String& title, juce::Colour, const juce::String& footswitchKey,
                        std::vector<juce::Component*> knobs, int columns);

        Section *amp = nullptr, *guitar = nullptr, *playing = nullptr, *presets = nullptr;
        Section *compressor = nullptr, *bloom = nullptr, *drive = nullptr, *echo = nullptr, *reverb = nullptr;

        juce::TextButton shineOnButton { "Shine On" };
        juce::TextButton wywhButton { "Wish You Were Here" };
        juce::Label hint;
        juce::Rectangle<int> header;

        static constexpr int headerHeight = 36, pedalHeight = 236;
    };
}
