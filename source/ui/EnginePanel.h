#pragma once

#include "Controls.h"
#include <initializer_list>
#include <set>
#include <vector>

namespace CrazyDiamondMachine
{
    /**
        Base of every engine page: a themed panel of Sections holding controls bound to the
        parameters that start with idPrefix.

        After building its own layout a panel calls finishConstruction(): any parameter with
        the prefix that no control shows yet gets a knob in a "More" section at the bottom, so
        a newly added parameter is never unreachable (the UI tests require the list to be empty).
    */
    class EnginePanel : public juce::Component
    {
    public:
        EnginePanel (juce::AudioProcessorValueTreeState&, const juce::String& idPrefix, const juce::String& tooltipFamily, const Theme&);
        ~EnginePanel() override;

        /** The height the panel needs at this width (it scrolls inside its layer page). */
        int getHeightForWidth (int width) const;

        /** The parameter ID prefix this panel shows (e.g. "layer1_an_"). */
        const juce::String& getParameterPrefix() const noexcept { return prefix; }

        /** Parameters with this panel's prefix that only the fallback "More" section shows. */
        const juce::StringArray& getUnplacedParameterIDs() const noexcept { return unplaced; }

        void paint (juce::Graphics&) override;
        void resized() override;

        static constexpr int cellW = 66, cellH = 74, margin = 10, gap = 8;
        static int sectionHeight (int rows, int cellHeight = cellH) { return Section::titleHeight + rows * cellHeight + Section::padding; }

        /** Lays sections side by side, widths in proportion to the weights (their column counts if none given). */
        static void layoutRow (juce::Rectangle<int> row, std::initializer_list<Section*>, std::initializer_list<float> weights = {}, int gapPx = gap);

    protected:
        virtual int getContentHeight() const = 0;
        virtual void layoutContent (juce::Rectangle<int> area) = 0;
        virtual void paintBackground (juce::Graphics&);

        juce::RangedAudioParameter& parameter (const juce::String& key) const;
        juce::String tooltipFor (const juce::String& key) const;

        Knob* knob (const juce::String& key, const juce::String& caption);
        ParamSwitch* toggle (const juce::String& key, const juce::String& caption, bool inverted = false);
        ChoiceButtons* choices (const juce::String& key, int columns, juce::StringArray labels = {},
                                ChoiceButtons::Look look = ChoiceButtons::Look::Segmented);
        /** Knob for floats, ints and choices (rotary switch), switch for bools. */
        juce::Component* control (const juce::String& key, const juce::String& caption);

        Section* section (const juce::String& title, int columns, std::initializer_list<juce::Component*> items = {});

        template <typename ComponentType>
        ComponentType* own (std::unique_ptr<ComponentType> component)
        {
            auto* raw = component.get();
            owned.push_back (std::move (component));
            return raw;
        }

        void markUsed (const juce::String& key) { used.insert (key); }
        void finishConstruction();

        juce::AudioProcessorValueTreeState& state;
        const juce::String prefix, family;
        VintageLookAndFeel lnf; // before every control, so it outlives them

    private:
        std::vector<std::unique_ptr<juce::Component>> owned;
        std::vector<std::unique_ptr<Section>> sections;
        std::set<juce::String> used;
        juce::StringArray unplaced;
        Section* more = nullptr;

        static constexpr int moreColumns = 14;
    };
}
