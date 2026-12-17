#include "PluginEditor.h"
#include "AboutBox.h"
#include "engines/EngineRegistry.h"
#include "engines/AnalogEngine.h"
#include "engines/ComboKeysEngine.h"
#include "engines/TapesEngine.h"
#include "ui/GuitarPanel.h"
#include "ui/RhythmPanel.h"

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

        presetBar = std::make_unique<PresetBar> (pluginProcessor.getPresetManager());
        addAndMakeVisible (*presetBar);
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

        // One tab per layer, showing the selected engine's page, plus the global effects.
        auto& state = pluginProcessor.getState();
        for (int i = 0; i < PluginProcessor::numLayers; ++i)
        {
            auto* page = new LayerEnginePage (state, i);
            const juce::String layerName = "Layer " + juce::String (i + 1) + " ";

            // Index order = EngineRegistry order.
            auto sine = std::make_unique<juce::Label> ("", "Sine Test has no controls: it plays a plain sine for checking signal flow.");
            page->addEnginePage (std::move (sine), [] (int) { return 40; });

            auto analog = std::make_unique<EngineParamsPanel> (state, AnalogEngine::paramIdPrefix (i), layerName + "Analog ");
            auto* analogPtr = analog.get();
            page->addEnginePage (std::move (analog), [analogPtr] (int w) { return analogPtr->getHeightForWidth (w); });

            auto ems = std::make_unique<EmsPanel> (state, i);
            auto* emsPtr = ems.get();
            page->addEnginePage (std::move (ems), [emsPtr] (int w) { return emsPtr->getHeightForWidth (w); });

            auto* tapesEngine = dynamic_cast<TapesEngine*> (pluginProcessor.getLayer (i).getEngine (3));
            auto tapes = std::make_unique<TapesPanel> (state, i, tapesEngine);
            auto* tapesPtr = tapes.get();
            page->addEnginePage (std::move (tapes), [tapesPtr] (int w) { return tapesPtr->getHeightForWidth (w); });

            auto combo = std::make_unique<EngineParamsPanel> (state, ComboKeysEngine::paramIdPrefix (i), layerName + "Combo Keys ");
            auto* comboPtr = combo.get();
            page->addEnginePage (std::move (combo), [comboPtr] (int w) { return comboPtr->getHeightForWidth (w); });

            auto guitar = std::make_unique<GuitarPanel> (state, i);
            auto* guitarPtr = guitar.get();
            page->addEnginePage (std::move (guitar), [guitarPtr] (int w) { return guitarPtr->getHeightForWidth (w); });

            auto rhythm = std::make_unique<RhythmPanel> (state, i);
            auto* rhythmPtr = rhythm.get();
            page->addEnginePage (std::move (rhythm), [rhythmPtr] (int w) { return rhythmPtr->getHeightForWidth (w); });

            engineTabs.addTab ("Layer " + juce::String (i + 1), Colours::panel, page, true);
        }

        effectsPanel = new EngineParamsPanel (state, "fx_", "FX ");
        auto* effectsViewport = new juce::Viewport();
        effectsViewport->setViewedComponent (effectsPanel, true);
        effectsViewport->setScrollBarsShown (true, false);
        engineTabs.addTab ("Effects", Colours::panel, effectsViewport, true);

        addAndMakeVisible (engineTabs);

        setSize (980, 856);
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
        presetBar->setBounds (area.removeFromTop (36));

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
        if (effectsPanel != nullptr)
            effectsPanel->setSize (panelWidth, effectsPanel->getHeightForWidth (panelWidth));
    }
}
