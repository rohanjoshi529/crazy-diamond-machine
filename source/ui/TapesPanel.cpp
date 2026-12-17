#include "TapesPanel.h"

namespace CrazyDiamondMachine
{
    TapesPanel::TapesPanel (juce::AudioProcessorValueTreeState& s, int layerIndex, TapesEngine* tapesEngine)
        : EnginePanel (s, TapesEngine::paramIdPrefix (layerIndex), "tp", Themes::tapes()),
          engine (tapesEngine)
    {
        voiceTabs = choices ("voice", 9, {}, ChoiceButtons::Look::FolderTabs);
        addAndMakeVisible (*voiceTabs);

        voiceSection = section ("Voice", 3, { knob ("attack", "Attack"), knob ("release", "Release"), control ("velocity", "Velocity"),
                                              knob ("tone", "Tone"), knob ("level", "Level"), nullptr });

        tapeSection = section ("Tape Transport", 4, { knob ("wow", "Wow"), knob ("flutter", "Flutter"), knob ("saturation", "Saturation"), knob ("hiss", "Hiss"),
                                                      knob ("condition", "Condition"), knob ("speed", "Speed"), control ("tapeLimit", "8 Sec Tape"), nullptr });

        source = choices ("source", 2, { "Tape Synthesis", "Your Samples" });

        loadButton.setTooltip ("Choose a folder of WAV files, one per key. Set the source to Your Samples to play them.");
        clearButton.setTooltip ("Forget the sample folder.");
        loadButton.onClick = [this] { chooseFolder(); };
        clearButton.onClick = [this]
        {
            if (engine != nullptr)
                engine->setSampleFolder (juce::File());
        };

        const auto& t = lnf.getTheme();
        for (auto* label : { &statusLabel, &folderLabel, &helpLabel })
            label->setColour (juce::Label::textColourId, t.text);
        folderLabel.setColour (juce::Label::textColourId, t.text.withAlpha (0.7f));
        helpLabel.setFont (juce::FontOptions (12.0f));
        helpLabel.setText ("Samples: one WAV per key, named by note (C3, F#4, Db2) or MIDI number (Flute_060.wav). "
                           "Missing keys use the nearest sample.",
                           juce::dontSendNotification);
        statusLabel.setTooltip ("Sample loading status.");
        folderLabel.setTooltip ("The sample folder in use. It is saved with your project and with user presets.");
        helpLabel.setTooltip ("How to name sample files.");

        samplesSection = section ("Samples", 1, { source, &loadButton, &clearButton, &statusLabel, &folderLabel, &helpLabel });
        samplesSection->customLayout = [this] (juce::Rectangle<int> area)
        {
            auto row = area.removeFromTop (30);
            source->setBounds (row.removeFromLeft (260).reduced (0, 2));
            row.removeFromLeft (12);
            loadButton.setBounds (row.removeFromLeft (180).reduced (0, 2));
            row.removeFromLeft (6);
            clearButton.setBounds (row.removeFromLeft (70).reduced (0, 2));
            row.removeFromLeft (12);
            statusLabel.setBounds (row);
            area.removeFromTop (4);
            folderLabel.setBounds (area.removeFromTop (22));
            helpLabel.setBounds (area);
        };

        finishConstruction();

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
        {
            statusLabel.setText ("(sample loading unavailable)", juce::dontSendNotification);
            return;
        }

        statusLabel.setText (engine->getStatusText(), juce::dontSendNotification);
        const auto folder = engine->getSampleFolder();
        folderLabel.setText (folder.isNotEmpty() ? folder : juce::String ("(no folder)"), juce::dontSendNotification);
    }

    int TapesPanel::getContentHeight() const
    {
        return tabsHeight + gap + sectionHeight (2) + gap + samplesHeight;
    }

    void TapesPanel::layoutContent (juce::Rectangle<int> area)
    {
        tabsArea = area.removeFromTop (tabsHeight);
        voiceTabs->setBounds (tabsArea);
        area.removeFromTop (gap);

        auto row = area.removeFromTop (sectionHeight (2));
        reelArea = row.removeFromLeft (reelWidth);
        row.removeFromLeft (gap);
        layoutRow (row, { voiceSection, tapeSection });

        area.removeFromTop (gap);
        samplesSection->setBounds (area.removeFromTop (samplesHeight));
    }

    void TapesPanel::paintBackground (juce::Graphics& g)
    {
        const auto& t = lnf.getTheme();
        const auto bounds = getLocalBounds().toFloat();

        g.setGradientFill (juce::ColourGradient::vertical (t.face.brighter (0.05f), 0.0f, t.face.darker (0.06f), bounds.getBottom()));
        g.fillAll();

        // Brown leatherette band behind the tabs, and a double rule round the face.
        if (! tabsArea.isEmpty())
        {
            g.setColour (t.control.darker (0.2f));
            g.fillRect (bounds.withHeight ((float) tabsArea.getBottom()));
        }
        g.setColour (t.sectionLine);
        g.drawRect (bounds.reduced (3.0f), 1.5f);
        g.drawRect (bounds.reduced (6.0f), 0.8f);

        if (reelArea.isEmpty())
            return;

        // Two reels with the tape running between them over a head block.
        const auto area = reelArea.toFloat().reduced (6.0f);
        const float radius = juce::jmin (area.getWidth() * 0.22f, area.getHeight() * 0.3f);
        const juce::Point<float> left (area.getX() + radius + 4.0f, area.getY() + radius + 6.0f);
        const juce::Point<float> right (area.getRight() - radius - 4.0f, left.y);
        const auto tape = juce::Colour (0xff5a3a22);
        const auto head = juce::Rectangle<float> (34.0f, 16.0f).withCentre ({ area.getCentreX(), left.y + radius + 8.0f });

        g.setColour (tape);
        g.drawLine (left.x, left.y + radius * 0.74f, head.getX(), head.getY(), 2.0f);
        g.drawLine (head.getRight(), head.getY(), right.x, right.y + radius * 0.74f, 2.0f);
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xffd9d9d9), head.getY(), juce::Colour (0xff7a7a7a), head.getBottom()));
        g.fillRoundedRectangle (head, 3.0f);

        Art::tapeReel (g, left, radius, juce::Colour (0xffcfc6b0), tape);
        Art::tapeReel (g, right, radius * 0.86f, juce::Colour (0xffcfc6b0), tape);

        auto text = area.withTrimmedTop (head.getBottom() - area.getY() + 6.0f);
        g.setColour (t.text);
        g.setFont (Fonts::display (34.0f, true));
        g.drawText ("Tapes", text.removeFromTop (40.0f), juce::Justification::centred);
        g.setFont (Fonts::engraved (11.0f));
        g.drawText ("TAPE-REPLAY KEYBOARD", text.removeFromTop (16.0f), juce::Justification::centred);
    }
}
