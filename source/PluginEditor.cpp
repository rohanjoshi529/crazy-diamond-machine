#include "PluginEditor.h"
#include "AboutBox.h"
#include "engines/EngineRegistry.h"
#include "engines/AnalogEngine.h"

namespace CrazyDiamondMachine
{
    namespace Colours
    {
        static const juce::Colour background { 0xff15161c };
        static const juce::Colour header     { 0xff22232d };
        static const juce::Colour panel      { 0xff1d1e26 };
        static const juce::Colour accent     { 0xff7fd1ff };
    }

    //==============================================================================
    LayerPanel::LayerPanel (juce::AudioProcessorValueTreeState& state, int layerIndex)
        : index (layerIndex)
    {
        addAndMakeVisible (enabledButton);
        enabledAttachment = std::make_unique<ButtonAttachment> (state, LayerParamIDs::enabled (index), enabledButton);

        // Items must exist before the attachment is created.
        engineBox.addItemList (EngineRegistry::getEngineNames(), 1);
        addAndMakeVisible (engineBox);
        engineAttachment = std::make_unique<ComboAttachment> (state, LayerParamIDs::engine (index), engineBox);

        setUpSlider (volume, "Volume");
        setUpSlider (pan, "Pan");
        setUpSlider (keyLow, "Key Low");
        setUpSlider (keyHigh, "Key High");

        volumeAttachment  = std::make_unique<SliderAttachment> (state, LayerParamIDs::volume (index), volume.slider);
        panAttachment     = std::make_unique<SliderAttachment> (state, LayerParamIDs::pan (index), pan.slider);
        keyLowAttachment  = std::make_unique<SliderAttachment> (state, LayerParamIDs::keyLow (index), keyLow.slider);
        keyHighAttachment = std::make_unique<SliderAttachment> (state, LayerParamIDs::keyHigh (index), keyHigh.slider);
    }

    void LayerPanel::setUpSlider (LabelledSlider& s, const juce::String& name)
    {
        s.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
        s.slider.setColour (juce::Slider::rotarySliderFillColourId, Colours::accent);
        addAndMakeVisible (s.slider);

        s.label.setText (name, juce::dontSendNotification);
        s.label.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (s.label);
    }

    void LayerPanel::paint (juce::Graphics& g)
    {
        g.setColour (Colours::panel);
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (2.0f), 6.0f);

        g.setColour (Colours::accent);
        g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        g.drawText ("LAYER " + juce::String (index + 1), getLocalBounds().reduced (12, 8).removeFromTop (24),
                    juce::Justification::centredLeft);
    }

    void LayerPanel::resized()
    {
        auto area = getLocalBounds().reduced (12, 8);
        auto top = area.removeFromTop (24);
        top.removeFromLeft (80);
        enabledButton.setBounds (top.removeFromLeft (60));
        engineBox.setBounds (top.removeFromLeft (160));

        area.removeFromTop (8);
        const int w = area.getWidth() / 4;

        for (auto* s : { &volume, &pan, &keyLow, &keyHigh })
        {
            auto cell = area.removeFromLeft (w);
            s->label.setBounds (cell.removeFromTop (18));
            s->slider.setBounds (cell.reduced (4));
        }
    }

    //==============================================================================
    PluginEditor::PluginEditor (PluginProcessor& p)
        : AudioProcessorEditor (&p), pluginProcessor (p)
    {
        titleLabel.setText ("CRAZY DIAMOND MACHINE", juce::dontSendNotification);
        titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
        titleLabel.setColour (juce::Label::textColourId, Colours::accent);
        addAndMakeVisible (titleLabel);

        aboutButton.onClick = [this] { AboutBox::show (this); };
        addAndMakeVisible (aboutButton);

        masterLabel.setText ("Master", juce::dontSendNotification);
        masterLabel.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (masterLabel);

        masterSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        masterSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 20);
        addAndMakeVisible (masterSlider);
        masterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            pluginProcessor.getState(), ParamIDs::masterVolume, masterSlider);

        for (int i = 0; i < PluginProcessor::numLayers; ++i)
        {
            layerPanels[(size_t) i] = std::make_unique<LayerPanel> (pluginProcessor.getState(), i);
            addAndMakeVisible (*layerPanels[(size_t) i]);
        }

        for (int i = 0; i < PluginProcessor::numLayers; ++i)
        {
            auto* panel = new EngineParamsPanel (pluginProcessor.getState(), AnalogEngine::paramIdPrefix (i),
                                                 "Layer " + juce::String (i + 1) + " Analog ");
            auto* viewport = new juce::Viewport();
            viewport->setViewedComponent (panel, true);
            viewport->setScrollBarsShown (true, false);
            engineParamPanels[(size_t) i] = panel;
            engineTabs.addTab ("Layer " + juce::String (i + 1) + " Analog", Colours::panel, viewport, true);

            auto* ems = new EmsPanel (pluginProcessor.getState(), i);
            auto* emsViewport = new juce::Viewport();
            emsViewport->setViewedComponent (ems, true);
            emsViewport->setScrollBarsShown (true, false);
            emsPanels[(size_t) i] = ems;
            engineTabs.addTab ("Layer " + juce::String (i + 1) + " EMS", Colours::panel, emsViewport, true);

            auto* tapesEngine = dynamic_cast<TapesEngine*> (pluginProcessor.getLayer (i).getEngine (3)); // registry index 3
            auto* tapes = new TapesPanel (pluginProcessor.getState(), i, tapesEngine);
            auto* tapesViewport = new juce::Viewport();
            tapesViewport->setViewedComponent (tapes, true);
            tapesViewport->setScrollBarsShown (true, false);
            tapesPanels[(size_t) i] = tapes;
            engineTabs.addTab ("Layer " + juce::String (i + 1) + " Tapes", Colours::panel, tapesViewport, true);

            auto* combo = new EngineParamsPanel (pluginProcessor.getState(), ComboKeysEngine::paramIdPrefix (i),
                                                 "Layer " + juce::String (i + 1) + " Combo Keys ");
            auto* comboViewport = new juce::Viewport();
            comboViewport->setViewedComponent (combo, true);
            comboViewport->setScrollBarsShown (true, false);
            comboPanels[(size_t) i] = combo;
            engineTabs.addTab ("Layer " + juce::String (i + 1) + " Combo", Colours::panel, comboViewport, true);

            auto* guitar = new GuitarPanel (pluginProcessor.getState(), i);
            auto* guitarViewport = new juce::Viewport();
            guitarViewport->setViewedComponent (guitar, true);
            guitarViewport->setScrollBarsShown (true, false);
            guitarPanels[(size_t) i] = guitar;
            engineTabs.addTab ("Layer " + juce::String (i + 1) + " Guitar", Colours::panel, guitarViewport, true);
        }
        addAndMakeVisible (engineTabs);

        setSize (980, 820);
    }

    PluginEditor::~PluginEditor() = default;

    void PluginEditor::paint (juce::Graphics& g)
    {
        g.fillAll (Colours::background);
        g.setColour (Colours::header);
        g.fillRect (getLocalBounds().removeFromTop (48));
    }

    void PluginEditor::resized()
    {
        auto area = getLocalBounds();
        auto header = area.removeFromTop (48).reduced (12, 8);

        aboutButton.setBounds (header.removeFromRight (80));
        header.removeFromRight (12);
        masterSlider.setBounds (header.removeFromRight (200));
        masterLabel.setBounds (header.removeFromRight (60));
        titleLabel.setBounds (header);

        area.reduce (8, 8);
        for (auto& panel : layerPanels)
            panel->setBounds (area.removeFromTop (120));

        area.removeFromTop (8);
        engineTabs.setBounds (area);

        const int panelWidth = juce::jmax (100, area.getWidth() - 16);
        for (auto* panel : engineParamPanels)
            if (panel != nullptr)
                panel->setSize (panelWidth, panel->getHeightForWidth (panelWidth));

        for (auto* panel : emsPanels)
            if (panel != nullptr)
                panel->setSize (panelWidth, panel->getHeightForWidth (panelWidth));

        for (auto* panel : tapesPanels)
            if (panel != nullptr)
                panel->setSize (panelWidth, panel->getHeightForWidth (panelWidth));

        for (auto* panel : comboPanels)
            if (panel != nullptr)
                panel->setSize (panelWidth, panel->getHeightForWidth (panelWidth));

        for (auto* panel : guitarPanels)
            if (panel != nullptr)
                panel->setSize (panelWidth, panel->getHeightForWidth (panelWidth));
    }
}
