#include "EnginePanel.h"

namespace CrazyDiamondMachine
{
    EnginePanel::EnginePanel (juce::AudioProcessorValueTreeState& s, const juce::String& idPrefix, const juce::String& tooltipFamily,
                              const Theme& theme)
        : state (s), prefix (idPrefix), family (tooltipFamily), lnf (theme)
    {
        setLookAndFeel (&lnf);
        setOpaque (true);
    }

    EnginePanel::~EnginePanel()
    {
        setLookAndFeel (nullptr);
    }

    juce::RangedAudioParameter& EnginePanel::parameter (const juce::String& key) const
    {
        auto* p = state.getParameter (prefix + key);
        jassert (p != nullptr); // a key that is not in the layout
        if (p == nullptr)
            p = dynamic_cast<juce::RangedAudioParameter*> (state.processor.getParameters().getFirst());
        return *p;
    }

    juce::String EnginePanel::tooltipFor (const juce::String& key) const
    {
        return Tooltips::forParameter (parameter (key), family, key);
    }

    Knob* EnginePanel::knob (const juce::String& key, const juce::String& caption)
    {
        markUsed (key);
        return own (std::make_unique<Knob> (state, parameter (key), caption, tooltipFor (key)));
    }

    ParamSwitch* EnginePanel::toggle (const juce::String& key, const juce::String& caption, bool inverted)
    {
        markUsed (key);
        return own (std::make_unique<ParamSwitch> (parameter (key), caption, tooltipFor (key), inverted));
    }

    ChoiceButtons* EnginePanel::choices (const juce::String& key, int columns, juce::StringArray labels, ChoiceButtons::Look look)
    {
        markUsed (key);
        return own (std::make_unique<ChoiceButtons> (parameter (key), std::move (labels), columns, tooltipFor (key), look));
    }

    juce::Component* EnginePanel::control (const juce::String& key, const juce::String& caption)
    {
        if (dynamic_cast<juce::AudioParameterBool*> (&parameter (key)) != nullptr)
            return toggle (key, caption);

        return knob (key, caption);
    }

    Section* EnginePanel::section (const juce::String& title, int columns, std::initializer_list<juce::Component*> items)
    {
        auto s = std::make_unique<Section> (title, columns);
        for (auto* item : items)
            s->add (item);

        auto* raw = s.get();
        addAndMakeVisible (*raw);
        sections.push_back (std::move (s));
        return raw;
    }

    void EnginePanel::finishConstruction()
    {
        std::vector<juce::Component*> extra;

        for (auto* p : state.processor.getParameters())
        {
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p);
            if (ranged == nullptr || ! ranged->paramID.startsWith (prefix))
                continue;

            const auto key = ranged->paramID.substring (prefix.length());
            if (used.count (key) > 0)
                continue;

            unplaced.add (ranged->paramID);
            extra.push_back (control (key, shortParameterName (*ranged)));
        }

        if (! extra.empty())
        {
            more = section ("More", moreColumns);
            for (auto* c : extra)
                more->add (c);
        }
    }

    int EnginePanel::getHeightForWidth (int) const
    {
        int height = margin * 2 + getContentHeight();
        if (more != nullptr)
            height += gap + sectionHeight (more->getRows());
        return height;
    }

    void EnginePanel::paintBackground (juce::Graphics& g)
    {
        g.fillAll (lnf.getTheme().face);
    }

    void EnginePanel::paint (juce::Graphics& g)
    {
        paintBackground (g);
    }

    void EnginePanel::resized()
    {
        auto area = getLocalBounds().reduced (margin);
        layoutContent (area.removeFromTop (getContentHeight()));

        if (more != nullptr)
        {
            area.removeFromTop (gap);
            more->setBounds (area.removeFromTop (sectionHeight (more->getRows())));
        }
    }

    void EnginePanel::layoutRow (juce::Rectangle<int> row, std::initializer_list<Section*> list, std::initializer_list<float> weights, int gapPx)
    {
        if (list.size() == 0)
            return;

        std::vector<float> w;
        if (weights.size() == list.size())
            w.assign (weights.begin(), weights.end());
        else
            for (auto* s : list)
                w.push_back ((float) s->getColumns());

        float total = 0.0f;
        for (auto v : w)
            total += v;

        const float available = (float) (row.getWidth() - gapPx * ((int) list.size() - 1));
        float x = (float) row.getX();
        size_t i = 0;

        for (auto* s : list)
        {
            const bool last = i + 1 == list.size();
            const int width = last ? row.getRight() - juce::roundToInt (x) : juce::roundToInt (available * w[i] / total);
            if (s != nullptr)
                s->setBounds (juce::roundToInt (x), row.getY(), width, row.getHeight());
            x += (float) (width + gapPx);
            ++i;
        }
    }
}
