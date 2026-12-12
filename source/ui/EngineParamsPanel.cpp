#include "EngineParamsPanel.h"

namespace CrazyDiamondMachine
{
    class EngineParamsPanel::Cell final : public juce::Component
    {
    public:
        Cell (juce::AudioProcessorValueTreeState& state, juce::RangedAudioParameter& param, const juce::String& text)
        {
            label.setText (text, juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setFont (juce::FontOptions (12.0f));
            label.setMinimumHorizontalScale (0.7f);
            addAndMakeVisible (label);

            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (&param))
            {
                combo.addItemList (choice->choices, 1);
                addAndMakeVisible (combo);
                comboAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, param.paramID, combo);
            }
            else if (dynamic_cast<juce::AudioParameterBool*> (&param) != nullptr)
            {
                toggle.setButtonText ("On");
                addAndMakeVisible (toggle);
                buttonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, param.paramID, toggle);
            }
            else
            {
                slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
                slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff7fd1ff));
                addAndMakeVisible (slider);
                sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, param.paramID, slider);
            }
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (3);
            label.setBounds (area.removeFromTop (18));

            if (comboAttachment != nullptr)
                combo.setBounds (area.withSizeKeepingCentre (area.getWidth(), 24));
            else if (buttonAttachment != nullptr)
                toggle.setBounds (area.withSizeKeepingCentre (60, 24));
            else
                slider.setBounds (area);
        }

    private:
        juce::Label label;
        juce::Slider slider;
        juce::ComboBox combo;
        juce::ToggleButton toggle;

        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttachment;
    };

    //==============================================================================
    EngineParamsPanel::EngineParamsPanel (juce::AudioProcessorValueTreeState& state, const juce::String& idPrefix,
                                          const juce::String& namePrefixToStrip,
                                          const juce::StringArray& excludeIdSubstrings)
    {
        for (auto* p : state.processor.getParameters())
        {
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p);
            if (ranged == nullptr || ! ranged->paramID.startsWith (idPrefix))
                continue;

            bool excluded = false;
            for (const auto& sub : excludeIdSubstrings)
                excluded = excluded || ranged->paramID.contains (sub);
            if (excluded)
                continue;

            auto name = ranged->getName (64);
            if (name.startsWith (namePrefixToStrip))
                name = name.substring (namePrefixToStrip.length());

            auto cell = std::make_unique<Cell> (state, *ranged, name);
            addAndMakeVisible (*cell);
            cells.push_back (std::move (cell));
        }
    }

    EngineParamsPanel::~EngineParamsPanel() = default;

    int EngineParamsPanel::getHeightForWidth (int width) const
    {
        const int columns = juce::jmax (1, width / cellWidth);
        const int rows = ((int) cells.size() + columns - 1) / columns;
        return rows * cellHeight + 8;
    }

    void EngineParamsPanel::resized()
    {
        const int columns = juce::jmax (1, getWidth() / cellWidth);

        for (size_t i = 0; i < cells.size(); ++i)
        {
            const int col = (int) i % columns;
            const int row = (int) i / columns;
            cells[i]->setBounds (col * cellWidth + 4, row * cellHeight + 4, cellWidth, cellHeight);
        }
    }
}
