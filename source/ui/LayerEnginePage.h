#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <memory>
#include <vector>

namespace CrazyDiamondMachine
{
    /**
        One layer's engine page: holds a page per engine (index = EngineRegistry index) and
        shows only the one the layer's engine parameter currently selects.
    */
    class LayerEnginePage final : public juce::Component, private juce::Timer
    {
    public:
        LayerEnginePage (juce::AudioProcessorValueTreeState& state, int layerIndex);
        ~LayerEnginePage() override;

        /** Adds the page for the next engine index. heightForWidth sizes it inside the scroll view. */
        void addEnginePage (std::unique_ptr<juce::Component> page, std::function<int (int)> heightForWidth);

        void resized() override;

        /** Shows the page of the engine the layer currently selects (a timer also does this, for host changes). */
        void syncToEngine();

    private:
        void timerCallback() override;
        void showEngine (int index);

        struct Page
        {
            std::unique_ptr<juce::Component> component;
            std::function<int (int)> heightForWidth;
        };

        std::atomic<float>* engineParam = nullptr;
        std::vector<Page> pages;
        juce::Viewport viewport;
        int shown = -1;
    };
}
