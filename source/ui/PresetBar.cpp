#include "PresetBar.h"
#include <algorithm>

namespace CrazyDiamondMachine
{
    namespace
    {
        void showWarning (const juce::String& title, const juce::String& message)
        {
            juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                              .withIconType (juce::MessageBoxIconType::WarningIcon)
                                              .withTitle (title)
                                              .withMessage (message)
                                              .withButton ("OK", 1),
                                          nullptr);
        }
    }

    PresetBar::PresetBar (PresetManager& manager) : presets (manager)
    {
        for (auto* c : { &categoryBox, &presetBox })
            addAndMakeVisible (*c);
        for (auto* b : { &previousButton, &nextButton, &saveButton, &loadButton })
            addAndMakeVisible (*b);
        addAndMakeVisible (description);

        categoryBox.setTooltip ("Browse one category, or all presets");
        presetBox.setTextWhenNothingSelected ("(no preset)");
        previousButton.setTooltip ("Previous preset in this category");
        nextButton.setTooltip ("Next preset in this category");
        saveButton.setTooltip ("Save the current sound as a user preset (XML)");
        loadButton.setTooltip ("Load a preset file from anywhere");

        description.setFont (juce::FontOptions (12.0f));
        description.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        description.setJustificationType (juce::Justification::centredLeft);
        description.setMinimumHorizontalScale (0.8f);

        categoryBox.onChange = [this] { refresh(); };
        presetBox.onChange = [this]
        {
            const int position = presetBox.getSelectedId() - 1;
            if (position >= 0 && position < (int) listed.size() && listed[(size_t) position] != presets.getCurrentIndex())
                presets.load (listed[(size_t) position]);
        };
        previousButton.onClick = [this] { presets.previous (selectedCategory()); };
        nextButton.onClick = [this] { presets.next (selectedCategory()); };
        saveButton.onClick = [this] { showSaveDialog(); };
        loadButton.onClick = [this] { showLoadDialog(); };

        presets.onChange = [this] { refresh(); };
        refresh();
        startTimerHz (4); // the host can restore a project (and its preset name) at any time
    }

    PresetBar::~PresetBar()
    {
        presets.onChange = nullptr;
        stopTimer();
    }

    juce::String PresetBar::selectedCategory() const
    {
        return categoryBox.getSelectedId() > 1 ? categoryBox.getText() : juce::String();
    }

    void PresetBar::refresh()
    {
        // Categories ("All" first), keeping the selection.
        const auto previousCategory = selectedCategory();
        const auto categories = presets.getCategories();
        categoryBox.clear (juce::dontSendNotification);
        categoryBox.addItem ("All", 1);
        for (int i = 0; i < categories.size(); ++i)
            categoryBox.addItem (categories[i], i + 2);
        const int categoryIndex = categories.indexOf (previousCategory);
        categoryBox.setSelectedId (categoryIndex >= 0 ? categoryIndex + 2 : 1, juce::dontSendNotification);

        // Presets of that category, with headings when showing everything.
        const auto& entries = presets.getEntries();
        listed = presets.getEntriesIn (selectedCategory());
        presetBox.clear (juce::dontSendNotification);
        juce::String heading;
        for (int i = 0; i < (int) listed.size(); ++i)
        {
            const auto& e = entries[(size_t) listed[(size_t) i]];
            if (selectedCategory().isEmpty() && e.category != heading)
            {
                heading = e.category;
                presetBox.addSectionHeading (heading);
            }
            presetBox.addItem (e.name, i + 1);
        }

        const int current = presets.getCurrentIndex();
        const auto it = std::find (listed.begin(), listed.end(), current);
        if (it != listed.end())
            presetBox.setSelectedId ((int) (it - listed.begin()) + 1, juce::dontSendNotification);
        else
            presetBox.setText (presets.getCurrentName(), juce::dontSendNotification);

        const auto text = current >= 0 ? entries[(size_t) current].description : juce::String();
        description.setText (text, juce::dontSendNotification);
        description.setTooltip (text);
        shownName = presets.getCurrentName();
    }

    void PresetBar::timerCallback()
    {
        if (presets.getCurrentName() != shownName)
            refresh();
    }

    void PresetBar::showSaveDialog()
    {
        auto* window = new juce::AlertWindow ("Save Preset", "Saved as XML in " + presets.getUserFolder().getFullPathName(),
                                              juce::MessageBoxIconType::NoIcon, this);
        window->addTextEditor ("name", presets.getCurrentName(), "Name");
        window->addTextEditor ("description", {}, "Description");
        window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

        juce::Component::SafePointer<PresetBar> safeThis (this);
        window->enterModalState (true, juce::ModalCallbackFunction::create ([safeThis, window] (int result)
        {
            if (result != 1 || safeThis == nullptr)
                return;

            const auto name = window->getTextEditorContents ("name");
            const auto file = safeThis->presets.save (name, window->getTextEditorContents ("description"));
            if (file == juce::File())
                showWarning ("Save Preset", "Could not save the preset \"" + name + "\".");
        }), true);
    }

    void PresetBar::showLoadDialog()
    {
        chooser = std::make_unique<juce::FileChooser> ("Load Preset", presets.getUserFolder(), "*.xml");
        juce::Component::SafePointer<PresetBar> safeThis (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safeThis] (const juce::FileChooser& fc)
        {
            if (safeThis == nullptr || fc.getResult() == juce::File())
                return;
            if (! safeThis->presets.loadFile (fc.getResult()))
                showWarning ("Load Preset", "That file is not a Crazy Diamond Machine preset.");
        });
    }

    void PresetBar::paint (juce::Graphics& g)
    {
        g.fillAll (juce::Colour (0xff23262e));
    }

    void PresetBar::resized()
    {
        auto area = getLocalBounds().reduced (12, 5);
        categoryBox.setBounds (area.removeFromLeft (120));
        area.removeFromLeft (8);
        previousButton.setBounds (area.removeFromLeft (28));
        area.removeFromLeft (4);
        presetBox.setBounds (area.removeFromLeft (240));
        area.removeFromLeft (4);
        nextButton.setBounds (area.removeFromLeft (28));
        area.removeFromLeft (8);
        loadButton.setBounds (area.removeFromRight (70));
        area.removeFromRight (6);
        saveButton.setBounds (area.removeFromRight (70));
        area.removeFromRight (8);
        description.setBounds (area);
    }
}
