#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "VintageLookAndFeel.h"
#include <cmath>
#include <functional>
#include <memory>
#include <optional>

namespace CrazyDiamondMachine
{
    /** Tooltip text for parameters, by family ("an", "ems", "tp", "ck", "gt", "rb", "fx", "layer") and key. */
    namespace Tooltips
    {
        juce::String forParameter (const juce::RangedAudioParameter&, const juce::String& family, const juce::String& key);
    }

    /** A parameter's name without the "Layer N <Engine> " or "FX " prefix. */
    juce::String shortParameterName (const juce::RangedAudioParameter&);

    //==============================================================================
    /**
        Rotary knob bound to a parameter, with its caption underneath. Continuous knobs show
        their value in place of the caption while hovered; stepped knobs (choices, whole
        numbers) always show it on a second line, like a rotary switch.
    */
    class Knob final : public juce::Component
    {
    public:
        Knob (juce::AudioProcessorValueTreeState&, juce::RangedAudioParameter&, const juce::String& caption, const juce::String& tooltip);
        ~Knob() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseEnter (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;

        juce::Slider& getSlider() noexcept { return slider; }

        /** No caption lines: the knob fills the cell (value in the tooltip and while dragging). */
        void setCompact (bool);
        /** Cap colour for the EMS knob style. */
        void setCapColour (juce::Colour);
        /** Colour of the value line (default: the theme accent), for knobs on coloured bodies such as pedals. */
        void setValueColour (juce::Colour);
        /** Replaces the value text (e.g. note names for key ranges). */
        void setValueFormatter (std::function<juce::String (double)>);

        static constexpr int lineHeight = 12;

    private:
        bool showsValue() const;

        juce::Slider slider;
        juce::String caption;
        bool stepped = false, compact = false, hovering = false;
        std::optional<juce::Colour> valueColour;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    //==============================================================================
    /** On/off switch for a bool (or two-choice) parameter, drawn in the theme's switch style. */
    class ParamSwitch final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        ParamSwitch (juce::RangedAudioParameter&, const juce::String& caption, const juce::String& tooltip, bool inverted = false);

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }

        bool isOn() const noexcept;
        void setStyle (SwitchStyle s) { style = s; repaint(); }
        void setTabColour (juce::Colour c) { tabColour = c; repaint(); }
        void setShowCaption (bool shouldShow) { showCaption = shouldShow; repaint(); }

    private:
        juce::String caption;
        bool inverted, showCaption = true;
        float value = 0.0f;
        std::optional<SwitchStyle> style;
        std::optional<juce::Colour> tabColour;
        juce::ParameterAttachment attachment;
    };

    //==============================================================================
    /** One button per value of a choice parameter (segmented switch, or folder tabs). */
    class ChoiceButtons final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        enum class Look { Segmented, FolderTabs };

        ChoiceButtons (juce::RangedAudioParameter&, juce::StringArray labels, int columns, const juce::String& tooltip,
                       Look look = Look::Segmented);

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;

        int getSelectedIndex() const noexcept { return selected; }
        juce::String getTooltip() override;

        /** Called whenever the value changes, from the UI or from the host. */
        std::function<void (int)> onChange;

    private:
        juce::Rectangle<float> cellBounds (int index) const;
        int indexAt (juce::Point<float>) const;

        juce::StringArray labels;
        juce::String baseTooltip;
        int columns, selected = 0, hovered = -1;
        Look look;
        juce::ParameterAttachment attachment;
    };

    //==============================================================================
    /**
        A float parameter switched between zero and its last non-zero value by a click, with a
        vertical drag to set the amount. Used for EMS pins, organ voice tabs and pedal footswitches.
    */
    class AmountToggle final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        using Painter = std::function<void (juce::Graphics&, juce::Rectangle<float>, float value, bool hovering)>;

        AmountToggle (juce::RangedAudioParameter&, float defaultOnValue, Painter, std::function<juce::String (float)> describe);

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseEnter (const juce::MouseEvent&) override { hovering = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override { hovering = false; repaint(); }

        float getValue() const noexcept { return value; }
        bool isOn() const noexcept { return std::abs (value) > 1.0e-4f; }

        std::function<void (float)> onChange;

    private:
        void valueChanged (float);

        juce::RangedAudioParameter& param;
        Painter painter;
        std::function<juce::String (float)> describe;
        float value = 0.0f, remembered, dragStartValue = 0.0f;
        bool dragging = false, hovering = false;
        juce::ParameterAttachment attachment;
    };

    //==============================================================================
    /** Organ drawbar for a 0-8 integer parameter: pull down to add the footage. */
    class Drawbar final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        Drawbar (juce::RangedAudioParameter&, const juce::String& footage, juce::Colour handle, const juce::String& tooltip);

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;

    private:
        juce::Rectangle<float> slotBounds() const;
        int valueAt (float y) const;

        juce::String footage;
        juce::Colour handle;
        float value = 0.0f;
        juce::ParameterAttachment attachment;
    };

    //==============================================================================
    /** A titled group of controls laid out in a grid of equal cells (or by a custom layout). */
    class Section : public juce::Component
    {
    public:
        Section (const juce::String& title, int columns);

        void add (juce::Component*); // nullptr leaves an empty cell
        void paint (juce::Graphics&) override;
        void resized() override;

        int getColumns() const noexcept { return columns; }
        int getRows() const noexcept;
        juce::Rectangle<int> getContentBounds() const;

        /** Optional control placed at the right end of the title rule (effect on/off lamps). */
        void setHeaderControl (juce::Component*);

        /** Replaces the frame drawing (pedals, amp heads). Gets the whole section area. */
        std::function<void (juce::Graphics&, juce::Rectangle<float>)> background;
        /** Replaces the grid layout; gets the content area. */
        std::function<void (juce::Rectangle<int>)> customLayout;

        const juce::String title;
        static constexpr int titleHeight = 24, padding = 6;

    private:
        int columns;
        std::vector<juce::Component*> items;
        juce::Component* headerControl = nullptr;
    };
}
