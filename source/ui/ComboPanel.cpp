#include "ComboPanel.h"
#include "engines/ComboKeysEngine.h"

namespace CrazyDiamondMachine
{
    namespace
    {
        const juce::Colour ivory { 0xfff3ead7 }, red { 0xffc8402e }, amber { 0xffe2b84a }, black { 0xff222222 };
        const juce::Colour brownBar { 0xff6b3a1e }, whiteBar { 0xffefe8da }, blackBar { 0xff1a1a1a };
    }

    AmountToggle* ComboPanel::stopTab (const juce::String& key, const juce::String& caption, juce::Colour colour)
    {
        markUsed (key);
        const auto theme = lnf.getTheme();

        auto painter = [caption, colour, theme] (juce::Graphics& g, juce::Rectangle<float> r, float v, bool hovering)
        {
            const bool on = v > 1.0e-4f;
            auto tab = r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 8.0f, 58.0f), r.getHeight() - 6.0f);
            tab = on ? tab.withTrimmedTop (3.0f) : tab.withTrimmedBottom (3.0f);

            g.setColour (juce::Colours::black.withAlpha (on ? 0.25f : 0.5f));
            g.fillRoundedRectangle (tab.translated (0.0f, on ? 1.0f : 3.0f), 5.0f);
            const auto fill = on ? colour : colour.darker (0.45f);
            g.setGradientFill (juce::ColourGradient::vertical (fill.brighter (0.25f), tab.getY(), fill.darker (0.2f), tab.getBottom()));
            g.fillRoundedRectangle (tab, 5.0f);
            g.setColour (on ? theme.lamp : juce::Colours::black.withAlpha (0.5f));
            g.drawRoundedRectangle (tab, 5.0f, on ? 1.6f : 1.0f);

            // Level bar along the bottom of the tab.
            auto bar = tab.reduced (6.0f, 0.0f).removeFromBottom (9.0f).withTrimmedBottom (4.0f);
            g.setColour (juce::Colours::black.withAlpha (0.25f));
            g.fillRect (bar);
            g.setColour (fill.contrasting (0.7f).withAlpha (0.8f));
            g.fillRect (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, v)));

            g.setColour (fill.contrasting (0.85f));
            g.setFont (Fonts::engraved (11.0f));
            g.drawFittedText (caption.toUpperCase(), tab.reduced (4.0f).withTrimmedBottom (8.0f).toNearestInt(), juce::Justification::centred, 3, 0.7f);

            if (hovering)
            {
                g.setColour (theme.accent.withAlpha (0.6f));
                g.drawRoundedRectangle (tab.expanded (1.5f), 6.0f, 1.0f);
            }
        };

        auto describe = [this, key] (float v)
        {
            const auto status = v > 1.0e-4f ? "on, level " + juce::String (juce::roundToInt (v * 100.0f)) + "%" : juce::String ("off");
            return tooltipFor (key) + "\nNow " + status + ". Click to switch, drag up or down to set the level.";
        };

        return own (std::make_unique<AmountToggle> (parameter (key), 0.8f, painter, describe));
    }

    ComboPanel::ComboPanel (juce::AudioProcessorValueTreeState& s, int layerIndex)
        : EnginePanel (s, ComboKeysEngine::paramIdPrefix (layerIndex), "ck", Themes::combo())
    {
        model = choices ("model", 3);
        addAndMakeVisible (*model);

        lowrey = section ("Lowrey Organ", 5, {
            stopTab ("lwFlute", "Flute", ivory), stopTab ("lwHarpsichord", "Harpsi- chord", amber), stopTab ("lwVibraharp", "Vibra- harp", red),
            stopTab ("lwGuitar", "Guitar", amber), stopTab ("lwMusicBox", "Music Box", ivory),
            knob ("lwVibratoDepth", "Vib Depth"), knob ("lwVibratoRate", "Vib Rate"), knob ("lwSustain", "Sustain"), knob ("lwBrilliance", "Brilliance"), nullptr });

        solina = section ("Solina Strings", 4, {
            stopTab ("solViolin", "Violin", ivory), stopTab ("solViola", "Viola", ivory), stopTab ("solCello", "Cello", amber), stopTab ("solBass", "Bass", black),
            knob ("solCrescendo", "Crescendo"), knob ("solSustain", "Sustain"), knob ("solEnsemble", "Ensemble"), knob ("solTone", "Tone") });

        output = section ("Output", 1, { knob ("level", "Level"), nullptr });

        // Combo organ: drawbars, percussion tabs, knobs.
        static const char* const footage[] = { "16'", "5 1/3'", "8'", "4'", "2 2/3'", "2'", "1 3/5'", "1 1/3'", "1'" };
        const juce::Colour handles[] = { brownBar, brownBar, whiteBar, whiteBar, blackBar, whiteBar, blackBar, blackBar, whiteBar };

        std::vector<juce::Component*> bars;
        for (int i = 0; i < 9; ++i)
        {
            const auto key = "drawbar" + juce::String (i + 1);
            markUsed (key);
            bars.push_back (own (std::make_unique<Drawbar> (parameter (key), footage[i], handles[i], tooltipFor (key))));
        }

        auto* perc = toggle ("percOn", "Perc");
        auto* third = toggle ("percHarmonic", "Third");
        auto* slow = toggle ("percDecay", "Slow");
        auto* soft = toggle ("percSoft", "Soft");
        perc->setTabColour (ivory);
        third->setTabColour (amber);
        slow->setTabColour (amber);
        soft->setTabColour (red);
        std::vector<ParamSwitch*> tabs { perc, third, slow, soft };

        std::vector<Knob*> knobs { knob ("keyClick", "Key Click"), knob ("cmVibrato", "Vibrato"), knob ("cmDrive", "Drive") };

        organ = section ("Combo Organ", 1);
        for (auto* c : bars)
            organ->add (c);
        for (auto* c : tabs)
            organ->add (c);
        for (auto* c : knobs)
            organ->add (c);

        organ->customLayout = [bars, tabs, knobs] (juce::Rectangle<int> area)
        {
            auto drawbars = area.removeFromLeft (juce::jmin (area.getWidth() / 2, 9 * 46));
            const int w = drawbars.getWidth() / 9;
            for (auto* c : bars)
                c->setBounds (drawbars.removeFromLeft (w));

            area.removeFromLeft (24);
            auto tabArea = area.removeFromLeft (2 * 70).withSizeKeepingCentre (2 * 70, juce::jmin (area.getHeight(), 2 * 80));
            for (size_t i = 0; i < tabs.size(); ++i)
                tabs[i]->setBounds (tabArea.getX() + (int) (i % 2) * 70, tabArea.getY() + (int) (i / 2) * (tabArea.getHeight() / 2),
                                    70, tabArea.getHeight() / 2);

            area.removeFromLeft (24);
            auto knobArea = area.removeFromLeft (juce::jmin (area.getWidth(), 3 * cellW)).withSizeKeepingCentre (juce::jmin (area.getWidth(), 3 * cellW), cellH + 10);
            const int kw = knobArea.getWidth() / 3;
            for (auto* k : knobs)
                k->setBounds (knobArea.removeFromLeft (kw));
        };

        model->onChange = [this] (int m) { showModel (m); };
        showModel (model->getSelectedIndex());

        finishConstruction();
    }

    void ComboPanel::showModel (int m)
    {
        // The instrument that plays is lit; the others stay editable, just dimmed.
        lowrey->setAlpha (m == 0 ? 1.0f : 0.5f);
        solina->setAlpha (m == 1 ? 1.0f : 0.5f);
        organ->setAlpha (m == 2 ? 1.0f : 0.5f);
    }

    int ComboPanel::getContentHeight() const
    {
        return headerHeight + gap + sectionHeight (2, 80) + gap + organHeight;
    }

    void ComboPanel::layoutContent (juce::Rectangle<int> area)
    {
        header = area.removeFromTop (headerHeight);
        model->setBounds (header.withTrimmedLeft (header.getWidth() - 420).reduced (10, 9));

        area.removeFromTop (gap);
        layoutRow (area.removeFromTop (sectionHeight (2, 80)), { lowrey, solina, output });
        area.removeFromTop (gap);
        organ->setBounds (area.removeFromTop (organHeight));
    }

    void ComboPanel::paintBackground (juce::Graphics& g)
    {
        const auto& t = lnf.getTheme();
        const auto bounds = getLocalBounds().toFloat();

        g.setGradientFill (juce::ColourGradient::vertical (t.face.brighter (0.1f), 0.0f, t.face.darker (0.25f), bounds.getBottom()));
        g.fillAll();

        if (! header.isEmpty())
        {
            const auto strip = bounds.withHeight ((float) header.getBottom() + 2.0f);
            Art::wood (g, strip, juce::Colour (0xff7a4a26), 29, false);
            g.setColour (t.accent);
            g.drawLine (0.0f, strip.getBottom(), bounds.getWidth(), strip.getBottom(), 1.5f);

            g.setColour (t.text);
            g.setFont (Fonts::display (28.0f, true));
            g.drawText ("Combo Keys", header.toFloat().withTrimmedLeft (8.0f), juce::Justification::centredLeft);
            g.setFont (Fonts::engraved (11.0f));
            g.drawText ("ORGAN  .  STRING ENSEMBLE  .  DRAWBARS", header.toFloat().withTrimmedLeft (180.0f).withTrimmedRight (430.0f),
                        juce::Justification::centredLeft);
        }

        g.setColour (t.accent.withAlpha (0.6f));
        g.drawRect (bounds.reduced (3.0f), 1.0f);
    }
}
