#include "GuitarPanel.h"
#include "engines/GuitarEngine.h"

namespace CrazyDiamondMachine
{
    GuitarPanel::GuitarPanel (juce::AudioProcessorValueTreeState& state, int layerIndex)
        : params (state, GuitarEngine::paramIdPrefix (layerIndex), "Layer " + juce::String (layerIndex + 1) + " Guitar ")
    {
        addAndMakeVisible (shineOnButton);
        addAndMakeVisible (wywhButton);
        addAndMakeVisible (hint);
        addAndMakeVisible (params);

        shineOnButton.onClick = [&state, layerIndex] { GuitarEngine::applyPreset (state, layerIndex, Guitar::Preset::ShineOn); };
        wywhButton.onClick = [&state, layerIndex] { GuitarEngine::applyPreset (state, layerIndex, Guitar::Preset::WishYouWereHere); };

        hint.setText ("Overlap notes to slide, detach to pick. Bend wheel = string bends, mod wheel / aftertouch = finger vibrato.",
                      juce::dontSendNotification);
        hint.setColour (juce::Label::textColourId, juce::Colours::grey);
        hint.setFont (juce::FontOptions (12.0f));
    }

    int GuitarPanel::getHeightForWidth (int width) const
    {
        return headerHeight + params.getHeightForWidth (width);
    }

    void GuitarPanel::resized()
    {
        auto area = getLocalBounds();
        auto header = area.removeFromTop (headerHeight).reduced (8, 8);

        shineOnButton.setBounds (header.removeFromLeft (110));
        header.removeFromLeft (6);
        wywhButton.setBounds (header.removeFromLeft (160));
        header.removeFromLeft (10);
        hint.setBounds (header);

        params.setBounds (area.withHeight (params.getHeightForWidth (area.getWidth())));
    }
}
