#include "RhythmPanel.h"
#include "engines/RhythmBoxEngine.h"

namespace CrazyDiamondMachine
{
    using namespace Rhythm;

    RhythmPanel::RhythmPanel (juce::AudioProcessorValueTreeState& state, int layerIndex)
        : params (state, RhythmBoxEngine::paramIdPrefix (layerIndex), "Layer " + juce::String (layerIndex + 1) + " Rhythm ",
                  { "_u_" })
    {
        addAndMakeVisible (mamaButton);
        addAndMakeVisible (copyButton);
        addAndMakeVisible (hint);
        addAndMakeVisible (params);

        mamaButton.onClick = [&state, layerIndex] { RhythmBoxEngine::applyMamaSetup (state, layerIndex); };
        copyButton.onClick = [&state, layerIndex] { RhythmBoxEngine::copyPatternToUser (state, layerIndex); };

        hint.setText ("Set Pattern Play to Host Sync or Free to run the pattern. The grid is the User pattern.",
                      juce::dontSendNotification);
        hint.setColour (juce::Label::textColourId, juce::Colours::grey);
        hint.setFont (juce::FontOptions (12.0f));

        for (int v = 0; v < numVoices; ++v)
        {
            auto label = std::make_unique<juce::Label>();
            label->setText (voiceNames[(size_t) v], juce::dontSendNotification);
            label->setFont (juce::FontOptions (12.0f));
            addAndMakeVisible (*label);
            rowLabels.push_back (std::move (label));

            for (int s = 0; s < numSteps; ++s)
            {
                auto button = std::make_unique<juce::ToggleButton>();
                button->setTooltip (juce::String (voiceNames[(size_t) v]) + " step " + juce::String (s + 1));
                addAndMakeVisible (*button);
                stepAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
                    state, RhythmBoxEngine::userStepId (layerIndex, v, s), *button));
                steps.push_back (std::move (button));
            }
        }
    }

    RhythmPanel::~RhythmPanel()
    {
        stepAttachments.clear(); // detach before the buttons go
    }

    int RhythmPanel::gridHeight() const
    {
        return numVoices * rowHeight + 12;
    }

    int RhythmPanel::getHeightForWidth (int width) const
    {
        return headerHeight + gridHeight() + params.getHeightForWidth (width);
    }

    void RhythmPanel::paint (juce::Graphics& g)
    {
        // Shade every other beat (4 steps) so the grid reads like a bar.
        const int gridWidth = getWidth() - labelWidth - 16;
        const float stepWidth = (float) gridWidth / (float) numSteps;
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        for (int beat = 0; beat < 4; beat += 2)
            g.fillRect (juce::Rectangle<float> ((float) (8 + labelWidth) + stepWidth * (float) (beat * 4), (float) headerHeight,
                                                stepWidth * 4.0f, (float) (numVoices * rowHeight)));
    }

    void RhythmPanel::resized()
    {
        auto area = getLocalBounds();
        auto header = area.removeFromTop (headerHeight).reduced (8, 6);
        mamaButton.setBounds (header.removeFromLeft (150));
        header.removeFromLeft (6);
        copyButton.setBounds (header.removeFromLeft (170));
        header.removeFromLeft (10);
        hint.setBounds (header);

        auto grid = area.removeFromTop (gridHeight()).withTrimmedLeft (8).withTrimmedRight (8);
        const float stepWidth = (float) (grid.getWidth() - labelWidth) / (float) numSteps;

        for (int v = 0; v < numVoices; ++v)
        {
            auto row = grid.removeFromTop (rowHeight);
            rowLabels[(size_t) v]->setBounds (row.removeFromLeft (labelWidth));
            for (int s = 0; s < numSteps; ++s)
            {
                const int x = row.getX() + (int) (stepWidth * (float) s);
                steps[(size_t) (v * numSteps + s)]->setBounds (x, row.getY(), (int) stepWidth, rowHeight);
            }
        }

        params.setBounds (area.withHeight (params.getHeightForWidth (area.getWidth())));
    }
}
