#include "LayerEnginePage.h"
#include "layers/Layer.h"

namespace CrazyDiamondMachine
{
    LayerEnginePage::LayerEnginePage (juce::AudioProcessorValueTreeState& state, int layerIndex)
        : engineParam (state.getRawParameterValue (LayerParamIDs::engine (layerIndex)))
    {
        viewport.setScrollBarsShown (true, false);
        viewport.setScrollBarThickness (10);
        addAndMakeVisible (viewport);
        startTimerHz (10); // follows the layer's engine selector (also host automation)
    }

    LayerEnginePage::~LayerEnginePage()
    {
        stopTimer();
        viewport.setViewedComponent (nullptr, false); // pages are owned here, not by the viewport
    }

    void LayerEnginePage::addEnginePage (std::unique_ptr<juce::Component> page, std::function<int (int)> heightForWidth)
    {
        pages.push_back ({ std::move (page), std::move (heightForWidth) });
        timerCallback();
    }

    void LayerEnginePage::timerCallback()
    {
        syncToEngine();
    }

    void LayerEnginePage::syncToEngine()
    {
        if (engineParam != nullptr)
            showEngine ((int) std::lround (engineParam->load()));
    }

    void LayerEnginePage::showEngine (int index)
    {
        if (index == shown || index < 0 || index >= (int) pages.size())
            return;

        shown = index;
        viewport.setViewedComponent (pages[(size_t) index].component.get(), false);
        resized();
    }

    void LayerEnginePage::resized()
    {
        viewport.setBounds (getLocalBounds());

        if (shown >= 0 && shown < (int) pages.size())
        {
            auto& page = pages[(size_t) shown];
            const int width = juce::jmax (100, getWidth() - viewport.getScrollBarThickness() - 4);
            page.component->setSize (width, juce::jmax (getHeight(), page.heightForWidth (width)));
        }
    }
}
