#include "FxStrip.h"

namespace CrazyDiamondMachine
{
    FxStrip::FxStrip (juce::AudioProcessorValueTreeState& s)
        : EnginePanel (s, "fx_", "fx", Themes::effects())
    {
        // Signal order, as in FxChain.
        unit ("Phaser", "phaser", { knob ("phaser_mix", "Mix"), knob ("phaser_rate", "Rate"), knob ("phaser_depth", "Depth"), knob ("phaser_feedback", "Feedback") }, 2);
        unit ("Rotary", "rotary", { knob ("rotary_mix", "Mix"), control ("rotary_fast", "Fast"), knob ("rotary_drive", "Drive"),
                                    knob ("rotary_balance", "Horn/Drum"), knob ("rotary_spread", "Spread"), nullptr }, 3);
        unit ("Chorus", "chorus", { knob ("chorus_mix", "Mix"), nullptr }, 1);
        unit ("Echo", "echo", { knob ("echo_mix", "Mix"), knob ("echo_heads", "Heads"), knob ("echo_sync", "Sync"), knob ("echo_time", "Spacing"),
                                knob ("echo_swell", "Swell"), knob ("echo_tone", "Tone"), knob ("echo_wow", "Wow"), nullptr }, 4);
        unit ("Spring", "spring", { knob ("spring_mix", "Mix"), knob ("spring_decay", "Decay"), knob ("spring_tone", "Tone"), nullptr }, 2);
        unit ("Hall", "hall", { knob ("hall_mix", "Mix"), knob ("hall_size", "Size"), knob ("hall_decay", "Decay"),
                                knob ("hall_damping", "Damping"), knob ("hall_predelay", "Pre-Delay"), nullptr }, 3);
        unit ("Gated", "gated", { knob ("gated_mix", "Mix"), knob ("gated_size", "Size"), knob ("gated_hold", "Hold"),
                                  knob ("gated_release", "Release"), knob ("gated_threshold", "Threshold"), nullptr }, 3);

        finishConstruction();
    }

    Section* FxStrip::unit (const juce::String& title, const juce::String& effect, std::initializer_list<juce::Component*> controls, int columns)
    {
        auto* s = section (title, columns, controls);

        // The parameter is a bypass; the lamp shows "in", so it is inverted.
        auto* lamp = toggle (effect + "_bypass", {}, true);
        lamp->setStyle (SwitchStyle::Lamp);
        lamp->setShowCaption (false);
        s->setHeaderControl (lamp);

        units.push_back (s);
        return s;
    }

    int FxStrip::getContentHeight() const
    {
        return preferredHeight - margin * 2;
    }

    void FxStrip::layoutContent (juce::Rectangle<int> area)
    {
        area.reduce (14, 0);
        const int count = (int) units.size();
        int columns = 0;
        for (auto* u : units)
            columns += u->getColumns();

        const float available = (float) (area.getWidth() - gap * (count - 1));
        float x = (float) area.getX();
        for (int i = 0; i < count; ++i)
        {
            const int w = i == count - 1 ? area.getRight() - juce::roundToInt (x)
                                         : juce::roundToInt (available * (float) units[(size_t) i]->getColumns() / (float) columns);
            units[(size_t) i]->setBounds (juce::roundToInt (x), area.getY(), w, area.getHeight());
            x += (float) (w + gap);
        }
    }

    void FxStrip::paintBackground (juce::Graphics& g)
    {
        const auto& t = lnf.getTheme();
        const auto bounds = getLocalBounds().toFloat();
        Art::brushedMetal (g, bounds, t.face);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawRect (bounds, 1.0f);

        // Rack ears.
        for (float x : { 10.0f, bounds.getRight() - 10.0f })
            for (float y : { 18.0f, bounds.getBottom() - 18.0f })
                Art::screw (g, { x, y }, 4.0f);
    }
}
