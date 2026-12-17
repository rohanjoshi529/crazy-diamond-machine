#include "PluginEditor.h"
#include "engines/TapesEngine.h"

namespace CrazyDiamondMachine
{
    PluginEditor::PluginEditor (PluginProcessor& p)
        : AudioProcessorEditor (&p), pluginProcessor (p),
          view (p.getState(), p.getPresetManager(),
                [&p] (int layerIndex) { return dynamic_cast<TapesEngine*> (p.getLayer (layerIndex).getEngine (3)); })
    {
        setLookAndFeel (&lnf);
        addAndMakeVisible (view);
        view.onScaleChosen = [this] (float scale) { setScale (scale); };

        constexpr int w = MainView::baseWidth, h = MainView::baseHeight;
        setResizable (true, true);
        setResizeLimits (juce::roundToInt ((float) w * MainView::minScale), juce::roundToInt ((float) h * MainView::minScale),
                         juce::roundToInt ((float) w * MainView::maxScale), juce::roundToInt ((float) h * MainView::maxScale));
        if (auto* constrainer = getConstrainer())
            constrainer->setFixedAspectRatio ((double) w / (double) h);

        const auto saved = pluginProcessor.getState().state.getProperty (scaleProperty, 1.0);
        setScale ((float) (double) saved);
    }

    PluginEditor::~PluginEditor()
    {
        setLookAndFeel (nullptr);
    }

    void PluginEditor::setScale (float scale)
    {
        scale = juce::jlimit (MainView::minScale, MainView::maxScale, scale);
        setSize (juce::roundToInt ((float) MainView::baseWidth * scale), juce::roundToInt ((float) MainView::baseHeight * scale));
    }

    void PluginEditor::paint (juce::Graphics& g)
    {
        g.fillAll (Themes::main().face);
    }

    void PluginEditor::resized()
    {
        const float scale = juce::jlimit (MainView::minScale, MainView::maxScale, (float) getWidth() / (float) MainView::baseWidth);
        view.setBounds (0, 0, MainView::baseWidth, MainView::baseHeight);
        view.setTransform (juce::AffineTransform::scale (scale));
        view.showScale (scale);
        pluginProcessor.getState().state.setProperty (scaleProperty, scale, nullptr);
    }
}
