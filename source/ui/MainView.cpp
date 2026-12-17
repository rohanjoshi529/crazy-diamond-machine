#include "MainView.h"
#include "AboutBox.h"
#include "AnalogPanel.h"
#include "ComboPanel.h"
#include "EmsPanel.h"
#include "GuitarPanel.h"
#include "RhythmPanel.h"
#include "TapesPanel.h"
#include "engines/EngineRegistry.h"
#include "layers/Layer.h"

namespace CrazyDiamondMachine
{
    namespace
    {
        /** The Sine Test engine has no controls: a placard says so. */
        class SinePanel final : public EnginePanel
        {
        public:
            SinePanel (juce::AudioProcessorValueTreeState& s, int layerIndex)
                : EnginePanel (s, "layer" + juce::String (layerIndex + 1) + "_sine_", "layer", Themes::main())
            {
                finishConstruction();
            }

        protected:
            int getContentHeight() const override { return 200; }
            void layoutContent (juce::Rectangle<int>) override {}

            void paintBackground (juce::Graphics& g) override
            {
                const auto& t = lnf.getTheme();
                g.fillAll (t.face);

                auto card = getLocalBounds().toFloat().withSizeKeepingCentre (520.0f, 180.0f).withY (40.0f);
                g.setColour (t.control);
                g.fillRoundedRectangle (card, 8.0f);
                g.setColour (t.sectionLine);
                g.drawRoundedRectangle (card, 8.0f, 1.2f);

                juce::Path wave;
                const auto waveArea = card.reduced (40.0f, 0.0f).withHeight (50.0f).withY (card.getY() + 18.0f);
                for (int i = 0; i <= 100; ++i)
                {
                    const float x = waveArea.getX() + waveArea.getWidth() * (float) i / 100.0f;
                    const float y = waveArea.getCentreY() - std::sin ((float) i / 100.0f * juce::MathConstants<float>::twoPi * 2.0f) * waveArea.getHeight() * 0.4f;
                    if (i == 0)
                        wave.startNewSubPath (x, y);
                    else
                        wave.lineTo (x, y);
                }
                g.setColour (t.accent);
                g.strokePath (wave, juce::PathStrokeType (2.0f));

                g.setColour (t.text);
                g.setFont (Fonts::display (28.0f, true));
                g.drawText ("Sine Test", card.withTrimmedTop (76.0f).withHeight (34.0f), juce::Justification::centred);
                g.setFont (Fonts::label (13.0f));
                g.drawText ("A plain sine for checking levels and signal flow. It has no controls.",
                            card.withTrimmedTop (112.0f).withHeight (24.0f), juce::Justification::centred);
            }
        };

        juce::String noteName (double value)
        {
            return juce::MidiMessage::getMidiNoteName (juce::roundToInt (value), true, true, 4);
        }
    }

    //==============================================================================
    LayerSelector::LayerSelector (juce::AudioProcessorValueTreeState& state)
        : engineNames (EngineRegistry::getEngineNames())
    {
        for (int i = 0; i < layerCount; ++i)
        {
            enabled[(size_t) i] = state.getRawParameterValue (LayerParamIDs::enabled (i));
            engine[(size_t) i] = state.getRawParameterValue (LayerParamIDs::engine (i));
        }

        timerCallback();
        startTimerHz (8);
    }

    LayerSelector::~LayerSelector()
    {
        stopTimer();
    }

    juce::String LayerSelector::letter (int layerIndex)
    {
        return juce::String::charToString ((juce::juce_wchar) ('A' + layerIndex));
    }

    juce::String LayerSelector::engineName (int layerIndex) const
    {
        return engineNames[shownEngine[(size_t) layerIndex]];
    }

    void LayerSelector::timerCallback()
    {
        bool changed = false;
        for (size_t i = 0; i < (size_t) layerCount; ++i)
        {
            const int on = enabled[i] != nullptr && enabled[i]->load() >= 0.5f ? 1 : 0;
            const int e = engine[i] != nullptr ? (int) std::lround (engine[i]->load()) : 0;
            changed = changed || on != shownEnabled[i] || e != shownEngine[i];
            shownEnabled[i] = on;
            shownEngine[i] = e;
        }

        if (changed)
            repaint();
    }

    juce::Rectangle<float> LayerSelector::buttonBounds (int i) const
    {
        const float w = ((float) getWidth() - 6.0f * (float) (layerCount - 1)) / (float) layerCount;
        return { (float) i * (w + 6.0f), 0.0f, w, (float) getHeight() };
    }

    int LayerSelector::indexAt (juce::Point<float> p) const
    {
        for (int i = 0; i < layerCount; ++i)
            if (buttonBounds (i).contains (p))
                return i;
        return -1;
    }

    void LayerSelector::setSelected (int index)
    {
        selected = index;
        repaint();
    }

    void LayerSelector::mouseDown (const juce::MouseEvent& e)
    {
        const int index = indexAt (e.position);
        if (index >= 0 && onSelect != nullptr)
            onSelect (index);
    }

    void LayerSelector::mouseMove (const juce::MouseEvent& e)
    {
        const int index = indexAt (e.position);
        if (index != hovered)
        {
            hovered = index;
            repaint();
        }
    }

    void LayerSelector::mouseExit (const juce::MouseEvent&)
    {
        hovered = -1;
        repaint();
    }

    juce::String LayerSelector::getTooltip()
    {
        const int index = indexAt (getMouseXYRelative().toFloat());
        if (index < 0)
            return "Layer selectors: click A or B to show that layer's controls.";

        return "Layer " + letter (index) + " (" + engineName (index) + ", " + (shownEnabled[(size_t) index] != 0 ? "on" : "off")
             + "): click to show its controls below. The lamp shows whether the layer is on.";
    }

    void LayerSelector::paint (juce::Graphics& g)
    {
        const auto& t = VintageLookAndFeel::themeOf (*this);

        for (int i = 0; i < layerCount; ++i)
        {
            const auto r = buttonBounds (i).reduced (1.0f);
            const bool isSelected = i == selected;
            auto fill = isSelected ? t.control.brighter (0.25f) : t.control;
            if (i == hovered && ! isSelected)
                fill = fill.brighter (0.12f);

            g.setGradientFill (juce::ColourGradient::vertical (fill.brighter (0.15f), r.getY(), fill.darker (0.3f), r.getBottom()));
            g.fillRoundedRectangle (r, 5.0f);
            g.setColour (isSelected ? t.accent : t.sectionLine);
            g.drawRoundedRectangle (r, 5.0f, isSelected ? 2.0f : 1.0f);

            auto text = r.reduced (4.0f);
            g.setColour (isSelected ? t.accent : t.text);
            g.setFont (Fonts::display (30.0f, true));
            g.drawText (letter (i), text.removeFromTop (text.getHeight() * 0.66f), juce::Justification::centred);
            g.setColour (t.text.withAlpha (0.8f));
            g.setFont (Fonts::label (10.0f, true));
            g.drawFittedText (engineName (i).toUpperCase(), text.toNearestInt(), juce::Justification::centred, 1, 0.6f);

            Art::lamp (g, juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ r.getRight() - 9.0f, r.getY() + 9.0f }), t.lamp,
                       shownEnabled[(size_t) i] != 0);
        }
    }

    //==============================================================================
    LayerStrip::LayerStrip (juce::AudioProcessorValueTreeState& state, int layerIndex) : index (layerIndex)
    {
        const auto tip = [&state] (const juce::String& id, const juce::String& key)
        {
            return Tooltips::forParameter (*state.getParameter (id), "layer", key);
        };

        power = std::make_unique<ParamSwitch> (*state.getParameter (LayerParamIDs::enabled (index)), "On",
                                               tip (LayerParamIDs::enabled (index), "enabled"));

        juce::StringArray labels;
        for (const auto& name : EngineRegistry::getEngineNames())
            labels.add (name.upToFirstOccurrenceOf (" ", false, false).toUpperCase());
        engine = std::make_unique<ChoiceButtons> (*state.getParameter (LayerParamIDs::engine (index)), labels, labels.size(),
                                                  tip (LayerParamIDs::engine (index), "engine"));

        const auto makeKnob = [&] (const juce::String& id, const juce::String& key, const juce::String& caption)
        {
            return std::make_unique<Knob> (state, *state.getParameter (id), caption, tip (id, key));
        };
        volume = makeKnob (LayerParamIDs::volume (index), "volume", "Volume");
        pan = makeKnob (LayerParamIDs::pan (index), "pan", "Pan");
        keyLow = makeKnob (LayerParamIDs::keyLow (index), "keyLow", "Lowest Key");
        keyHigh = makeKnob (LayerParamIDs::keyHigh (index), "keyHigh", "Highest Key");
        keyLow->setValueFormatter (noteName);
        keyHigh->setValueFormatter (noteName);

        addAndMakeVisible (*power);
        addAndMakeVisible (*engine);
        for (auto* k : { volume.get(), pan.get(), keyLow.get(), keyHigh.get() })
            addAndMakeVisible (*k);
    }

    void LayerStrip::paint (juce::Graphics& g)
    {
        const auto& t = VintageLookAndFeel::themeOf (*this);
        const auto r = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient::vertical (t.control.brighter (0.08f), 0.0f, t.control.darker (0.3f), r.getBottom()));
        g.fillRect (r);
        g.setColour (t.sectionLine);
        g.drawLine (0.0f, r.getBottom() - 0.5f, r.getRight(), r.getBottom() - 0.5f, 1.0f);

        g.setColour (t.accent);
        g.setFont (Fonts::display (24.0f, true));
        g.drawText ("Layer " + LayerSelector::letter (index), r.withWidth (120.0f).withTrimmedLeft (14.0f), juce::Justification::centredLeft);

        g.setColour (t.text.withAlpha (0.6f));
        g.setFont (Fonts::engraved (10.0f));
        g.drawText ("ENGINE", engine->getBounds().toFloat().withY (2.0f).withHeight (12.0f), juce::Justification::centredLeft);
    }

    void LayerStrip::resized()
    {
        auto area = getLocalBounds().reduced (10, 2);
        area.removeFromLeft (112);
        power->setBounds (area.removeFromLeft (44));
        area.removeFromLeft (12);

        for (auto* k : { keyHigh.get(), keyLow.get(), pan.get(), volume.get() })
            k->setBounds (area.removeFromRight (70));
        area.removeFromRight (16);

        engine->setBounds (area.withSizeKeepingCentre (area.getWidth(), 28).translated (0, 5));
    }

    //==============================================================================
    TopBar::TopBar (juce::AudioProcessorValueTreeState& state, PresetManager& presets)
        : presetBar (presets), layers (state)
    {
        addAndMakeVisible (presetBar);
        addAndMakeVisible (layers);

        auto& masterParam = *state.getParameter (ParamIDs::masterVolume);
        master = std::make_unique<Knob> (state, masterParam, "Master", Tooltips::forParameter (masterParam, "layer", "master_volume"));
        addAndMakeVisible (*master);

        for (int percent = 75; percent <= 200; percent += 25)
            scaleBox.addItem (juce::String (percent) + "%", percent);
        showScale (1.0f);
        scaleBox.setTooltip ("Window size, from 75% to 200%. You can also drag the bottom-right corner.");
        scaleBox.onChange = [this]
        {
            const int percent = scaleBox.getSelectedId();
            if (percent > 0 && onScaleChosen != nullptr)
                onScaleChosen ((float) percent / 100.0f);
        };
        addAndMakeVisible (scaleBox);

        aboutButton.setTooltip ("About Crazy Diamond Machine: version and build date.");
        aboutButton.onClick = [this] { AboutBox::show (this); };
        addAndMakeVisible (aboutButton);
    }

    void TopBar::showScale (float scale)
    {
        const int percent = juce::roundToInt (scale * 100.0f);
        if (percent % 25 == 0 && percent >= 75 && percent <= 200)
            scaleBox.setSelectedId (percent, juce::dontSendNotification);
        else
            scaleBox.setText (juce::String (percent) + "%", juce::dontSendNotification);
    }

    void TopBar::paint (juce::Graphics& g)
    {
        const auto& t = VintageLookAndFeel::themeOf (*this);
        const auto r = getLocalBounds().toFloat();

        g.setGradientFill (juce::ColourGradient::vertical (t.face.brighter (0.12f), 0.0f, t.face.darker (0.2f), r.getBottom()));
        g.fillRect (r);
        g.setColour (t.accent);
        g.drawLine (0.0f, r.getBottom() - 2.5f, r.getRight(), r.getBottom() - 2.5f, 1.0f);
        g.setColour (t.accent.withAlpha (0.4f));
        g.drawLine (0.0f, r.getBottom() - 0.5f, r.getRight(), r.getBottom() - 0.5f, 1.0f);

        // Logo: a faceted diamond and the name in the storybook serif.
        Art::diamond (g, { 16.0f, 14.0f, 46.0f, 46.0f }, t.accent);
        g.setColour (t.text);
        g.setFont (Fonts::display (31.0f, true));
        g.drawText ("Crazy Diamond", juce::Rectangle<float> (72.0f, 6.0f, 230.0f, 38.0f), juce::Justification::centredLeft);
        g.setColour (t.accent);
        g.setFont (Fonts::engraved (13.0f).withExtraKerningFactor (0.45f));
        g.drawText ("MACHINE", juce::Rectangle<float> (75.0f, 44.0f, 230.0f, 18.0f), juce::Justification::centredLeft);
    }

    void TopBar::resized()
    {
        auto area = getLocalBounds().reduced (12, 8);
        area.removeFromBottom (3);
        area.removeFromLeft (300);

        auto right = area.removeFromRight (84);
        scaleBox.setBounds (right.removeFromTop (26));
        right.removeFromTop (6);
        aboutButton.setBounds (right.removeFromTop (24));
        area.removeFromRight (10);

        master->setBounds (area.removeFromRight (66));
        area.removeFromRight (10);
        layers.setBounds (area.removeFromRight (132));
        area.removeFromRight (16);

        presetBar.setBounds (area);
    }

    //==============================================================================
    MainView::MainView (juce::AudioProcessorValueTreeState& s, PresetManager& presets, std::function<TapesEngine* (int)> tapesEngineFor)
        : state (s)
    {
        setLookAndFeel (&lnf);
        setOpaque (true);

        topBar = std::make_unique<TopBar> (state, presets);
        topBar->onScaleChosen = [this] (float scale)
        {
            if (onScaleChosen != nullptr)
                onScaleChosen (scale);
        };
        topBar->getLayerSelector().onSelect = [this] (int index) { selectLayer (index); };
        addAndMakeVisible (*topBar);

        for (int i = 0; i < layerCount; ++i)
        {
            strips[(size_t) i] = std::make_unique<LayerStrip> (state, i);
            addChildComponent (*strips[(size_t) i]);

            auto page = std::make_unique<LayerEnginePage> (state, i);
            const auto add = [this, &page] (auto panel)
            {
                auto* raw = panel.get();
                panels.push_back (raw);
                page->addEnginePage (std::move (panel), [raw] (int width) { return raw->getHeightForWidth (width); });
            };

            // One page per engine, in EngineRegistry order.
            add (std::make_unique<SinePanel> (state, i));
            add (std::make_unique<AnalogPanel> (state, i));
            add (std::make_unique<EmsPanel> (state, i));
            add (std::make_unique<TapesPanel> (state, i, tapesEngineFor != nullptr ? tapesEngineFor (i) : nullptr));
            add (std::make_unique<ComboPanel> (state, i));
            add (std::make_unique<GuitarPanel> (state, i));
            add (std::make_unique<RhythmPanel> (state, i));

            pages[(size_t) i] = std::move (page);
            addChildComponent (*pages[(size_t) i]);
        }

        effects = std::make_unique<FxStrip> (state);
        panels.push_back (effects.get());
        addAndMakeVisible (*effects);

        const int saved = (int) state.state.getProperty (selectedLayerProperty, 0);
        selectLayer (juce::jlimit (0, layerCount - 1, saved));
    }

    MainView::~MainView()
    {
        setLookAndFeel (nullptr);
    }

    void MainView::selectLayer (int index)
    {
        selected = juce::jlimit (0, layerCount - 1, index);
        for (int i = 0; i < layerCount; ++i)
        {
            strips[(size_t) i]->setVisible (i == selected);
            pages[(size_t) i]->setVisible (i == selected);
        }
        topBar->getLayerSelector().setSelected (selected);
        state.state.setProperty (selectedLayerProperty, selected, nullptr);
    }

    void MainView::syncToState()
    {
        for (auto& page : pages)
            page->syncToEngine();
    }

    void MainView::showScale (float scale)
    {
        topBar->showScale (scale);
    }

    void MainView::paint (juce::Graphics& g)
    {
        const auto& t = lnf.getTheme();
        g.fillAll (t.face);

        if (! engineArea.isEmpty())
        {
            g.setColour (t.sectionLine);
            g.drawRoundedRectangle (engineArea.toFloat().expanded (2.0f), 4.0f, 1.0f);
        }
    }

    void MainView::resized()
    {
        auto area = getLocalBounds();
        topBar->setBounds (area.removeFromTop (76));

        const auto stripArea = area.removeFromTop (60);
        for (auto& strip : strips)
            strip->setBounds (stripArea);

        effects->setBounds (area.removeFromBottom (FxStrip::preferredHeight));
        engineArea = area.reduced (8, 6);
        for (auto& page : pages)
            page->setBounds (engineArea);
    }
}
