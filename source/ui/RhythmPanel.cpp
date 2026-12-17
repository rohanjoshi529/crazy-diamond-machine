#include "RhythmPanel.h"
#include "engines/RhythmBoxEngine.h"

namespace CrazyDiamondMachine
{
    using namespace Rhythm;

    int RhythmPanel::gridHeight()
    {
        return Section::titleHeight + numberHeight + numVoices * rowHeight + Section::padding + 4;
    }

    RhythmPanel::RhythmPanel (juce::AudioProcessorValueTreeState& s, int layerIndex)
        : EnginePanel (s, RhythmBoxEngine::paramIdPrefix (layerIndex), "rb", Themes::rhythm())
    {
        mamaButton.setTooltip ("Sets up the Mama-style gated pattern: pattern, voices, gated reverb and echo.");
        copyButton.setTooltip ("Copies the selected preset pattern into the User grid so you can edit it.");
        mamaButton.onClick = [this, layerIndex] { RhythmBoxEngine::applyMamaSetup (state, layerIndex); };
        copyButton.onClick = [this, layerIndex] { RhythmBoxEngine::copyPatternToUser (state, layerIndex); };
        hint.setText ("Set Pattern Play to Host Sync or Free to run the pattern. The grid is the User pattern.", juce::dontSendNotification);
        hint.setFont (juce::FontOptions (12.0f));
        hint.setTooltip ("How to start the Rhythm Box.");
        for (auto* c : std::initializer_list<juce::Component*> { &mamaButton, &copyButton, &hint })
            addAndMakeVisible (c);

        pattern = section ("Pattern", 5, { knob ("playMode", "Pattern Play"), knob ("pattern", "Pattern"), knob ("tempo", "Free Tempo"),
                                           knob ("swing", "Swing"), knob ("length", "Length") });
        gated = section ("Gated Reverb", 4, { knob ("gatedSend", "Send"), knob ("gatedSize", "Size"), knob ("gatedHold", "Hold"), knob ("gatedRelease", "Release") });
        echo = section ("Echo", 3, { knob ("echoSend", "Send"), knob ("echoSync", "Time"), knob ("echoFeedback", "Repeats") });
        output = section ("Output", 1, { knob ("level", "Level") });

        // Step grid: per voice a label, three small knobs and 16 pads.
        std::vector<Knob*> voiceKnobs;
        std::vector<ParamSwitch*> pads;
        for (int v = 0; v < numVoices; ++v)
        {
            const juce::String key (voiceKeys[(size_t) v]);
            for (auto* suffix : { "_level", "_tune", "_decay" })
            {
                auto* k = knob (key + suffix, {});
                k->setCompact (true);
                voiceKnobs.push_back (k);
            }

            for (int step = 0; step < numSteps; ++step)
            {
                auto* pad = toggle ("u_" + key + "_" + juce::String (step + 1), {});
                pad->setStyle (SwitchStyle::Pad);
                pad->setTabColour (step % 4 == 0 ? juce::Colour (0xff6a5444) : juce::Colour (0xff4a3c31));
                pads.push_back (pad);
            }
        }

        grid = section ("Step Grid  (User Pattern)", 1);
        for (auto* k : voiceKnobs)
            grid->add (k);
        for (auto* p : pads)
            grid->add (p);

        grid->customLayout = [voiceKnobs, pads] (juce::Rectangle<int> area)
        {
            area.removeFromTop (numberHeight);
            const float stepWidth = (float) (area.getWidth() - labelWidth - 3 * knobColumn - 8) / (float) numSteps;
            for (int v = 0; v < numVoices; ++v)
            {
                auto row = area.removeFromTop (rowHeight);
                row.removeFromLeft (labelWidth);
                for (int k = 0; k < 3; ++k)
                    voiceKnobs[(size_t) (v * 3 + k)]->setBounds (row.removeFromLeft (knobColumn));
                row.removeFromLeft (8);
                for (int step = 0; step < numSteps; ++step)
                    pads[(size_t) (v * numSteps + step)]->setBounds (juce::Rectangle<float> ((float) row.getX() + stepWidth * (float) step, (float) row.getY(),
                                                                                             stepWidth, (float) rowHeight).toNearestInt().reduced (1));
            }
        };

        grid->background = [this] (juce::Graphics& g, juce::Rectangle<float> r)
        {
            const auto& t = lnf.getTheme();
            Art::sectionFrame (g, r.reduced (1.0f), "Step Grid  (User Pattern)", t);

            const auto content = grid->getContentBounds().toFloat();
            const float stepsX = content.getX() + (float) (labelWidth + 3 * knobColumn + 8);
            const float stepWidth = (content.getRight() - stepsX) / (float) numSteps;

            g.setFont (Fonts::label (11.0f, true));
            g.setColour (t.text.withAlpha (0.8f));
            const char* const knobNames[] = { "LVL", "TUNE", "DCY" };
            for (int k = 0; k < 3; ++k)
                g.drawText (knobNames[k], juce::Rectangle<float> (content.getX() + (float) (labelWidth + k * knobColumn), content.getY(), (float) knobColumn, (float) numberHeight),
                            juce::Justification::centred);

            for (int step = 0; step < numSteps; ++step)
            {
                const auto column = juce::Rectangle<float> (stepsX + stepWidth * (float) step, content.getY(), stepWidth,
                                                            (float) (numberHeight + numVoices * rowHeight));
                if ((step / 4) % 2 == 0)
                {
                    g.setColour (juce::Colours::white.withAlpha (0.04f));
                    g.fillRect (column);
                }
                g.setColour (step % 4 == 0 ? t.accent : t.text.withAlpha (0.7f));
                g.drawText (juce::String (step + 1), column.withHeight ((float) numberHeight), juce::Justification::centred);
            }

            g.setFont (Fonts::display (15.0f, true));
            g.setColour (t.text);
            for (int v = 0; v < numVoices; ++v)
                g.drawText (voiceNames[(size_t) v], juce::Rectangle<float> (content.getX() + 4.0f, content.getY() + (float) (numberHeight + v * rowHeight),
                                                                            (float) labelWidth - 8.0f, (float) rowHeight),
                            juce::Justification::centredLeft);
        };

        finishConstruction();
    }

    int RhythmPanel::getContentHeight() const
    {
        return headerHeight + gap + sectionHeight (1) + gap + gridHeight();
    }

    void RhythmPanel::layoutContent (juce::Rectangle<int> area)
    {
        header = area.removeFromTop (headerHeight);
        auto row = header.withTrimmedLeft (200).reduced (0, 4);
        mamaButton.setBounds (row.removeFromLeft (160));
        row.removeFromLeft (8);
        copyButton.setBounds (row.removeFromLeft (180));
        row.removeFromLeft (14);
        hint.setBounds (row);

        area.removeFromTop (gap);
        layoutRow (area.removeFromTop (sectionHeight (1)), { pattern, gated, echo, output });
        area.removeFromTop (gap);
        grid->setBounds (area.removeFromTop (gridHeight()));
    }

    void RhythmPanel::paintBackground (juce::Graphics& g)
    {
        const auto& t = lnf.getTheme();
        const auto bounds = getLocalBounds().toFloat();
        Art::wood (g, bounds, juce::Colour (0xff6e4526), 41, false);

        const auto face = bounds.reduced (6.0f);
        g.setGradientFill (juce::ColourGradient::vertical (t.face.brighter (0.08f), face.getY(), t.face.darker (0.2f), face.getBottom()));
        g.fillRoundedRectangle (face, 6.0f);
        g.setColour (t.accent.withAlpha (0.5f));
        g.drawRoundedRectangle (face, 6.0f, 1.0f);

        if (! header.isEmpty())
        {
            g.setColour (t.accent);
            g.setFont (Fonts::display (26.0f, true));
            g.drawText ("Rhythm Box", header.toFloat().withTrimmedLeft (8.0f), juce::Justification::centredLeft);
        }
    }
}
