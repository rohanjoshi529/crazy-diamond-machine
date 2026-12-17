#pragma once

#include "Theme.h"

namespace CrazyDiamondMachine
{
    /**
        Look and feel for one themed panel: knobs, switches, buttons, menus, tooltips and
        scrollbars, all drawn as vectors. Each engine panel owns one with its own Theme.
    */
    class VintageLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        explicit VintageLookAndFeel (const Theme&);

        const Theme& getTheme() const noexcept { return theme; }

        /** The theme of the look and feel a component uses (the main theme if it is not a vintage one). */
        static const Theme& themeOf (juce::Component&);

        /** Slider property holding an ARGB cap colour for the EMS knob style. */
        static constexpr const char* capColourProperty = "capColour";

        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                               float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
        void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos, float minSliderPos,
                               float maxSliderPos, juce::Slider::SliderStyle, juce::Slider&) override;

        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                                   bool isMouseOverButton, bool isButtonDown) override;
        juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

        void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown, int buttonX, int buttonY,
                           int buttonW, int buttonH, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

        juce::Font getLabelFont (juce::Label&) override;
        juce::Font getPopupMenuFont() override;
        void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;

        juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                               juce::Rectangle<int> parentArea) override;
        void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;

        void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int width, int height, bool isScrollbarVertical,
                            int thumbStartPosition, int thumbSize, bool isMouseOver, bool isMouseDown) override;
        void drawCornerResizer (juce::Graphics&, int w, int h, bool isMouseOver, bool isMouseDragging) override;

        /** Label property: when set, the label keeps its own font instead of the theme's sans. */
        static constexpr const char* keepFontProperty = "keepFont";

    private:
        void drawScale (juce::Graphics&, juce::Point<float> centre, float radius, float start, float end, juce::Slider&) const;

        Theme theme;
    };
}
