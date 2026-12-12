#include "TapesPanel.h"

namespace CrazyDiamondMachine
{
    TapesPanel::TapesPanel (juce::AudioProcessorValueTreeState& state, int layerIndex, TapesEngine* tapesEngine)
        : engine (tapesEngine),
          params (state, TapesEngine::paramIdPrefix (layerIndex), "Layer " + juce::String (layerIndex + 1) + " Tapes ")
    {
        addAndMakeVisible (loadButton);
        addAndMakeVisible (clearButton);
        addAndMakeVisible (statusLabel);
        addAndMakeVisible (folderLabel);
        addAndMakeVisible (helpLabel);
        addAndMakeVisible (params);

        loadButton.onClick = [this] { chooseFolder(); };
        clearButton.onClick = [this]
        {
            if (engine != nullptr)
                engine->setSampleFolder (juce::File());
        };

        folderLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
        helpLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
        helpLabel.setFont (juce::FontOptions (12.0f));
        helpLabel.setText ("Sample mode: one WAV per key, named by note (C3, F#4, Db2) or MIDI number (Flute_060.wav). "
                           "Set Source to Samples; missing keys use the nearest sample.",
                           juce::dontSendNotification);

        timerCallback();
        startTimerHz (4);
    }

    TapesPanel::~TapesPanel()
    {
        stopTimer();
    }

    void TapesPanel::chooseFolder()
    {
        chooser = std::make_unique<juce::FileChooser> ("Choose a folder of WAV files (one per key)",
                                                       juce::File::getSpecialLocation (juce::File::userMusicDirectory));

        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                              [safeThis = juce::Component::SafePointer<TapesPanel> (this)] (const juce::FileChooser& fc)
                              {
                                  if (safeThis == nullptr)
                                      return;

                                  const auto result = fc.getResult();
                                  if (result != juce::File() && safeThis->engine != nullptr)
                                      safeThis->engine->setSampleFolder (result);
                              });
    }

    void TapesPanel::timerCallback()
    {
        if (engine == nullptr)
            return;

        statusLabel.setText (engine->getStatusText(), juce::dontSendNotification);
        const auto folder = engine->getSampleFolder();
        folderLabel.setText (folder.isNotEmpty() ? folder : juce::String ("(no folder)"), juce::dontSendNotification);
    }

    int TapesPanel::getHeightForWidth (int width) const
    {
        return headerHeight + params.getHeightForWidth (width);
    }

    void TapesPanel::resized()
    {
        auto area = getLocalBounds();
        auto header = area.removeFromTop (headerHeight).reduced (8, 4);

        auto row = header.removeFromTop (28);
        loadButton.setBounds (row.removeFromLeft (170));
        row.removeFromLeft (6);
        clearButton.setBounds (row.removeFromLeft (60));
        row.removeFromLeft (10);
        statusLabel.setBounds (row);

        folderLabel.setBounds (header.removeFromTop (22));
        helpLabel.setBounds (header);

        params.setBounds (area.withHeight (params.getHeightForWidth (area.getWidth())));
    }
}
