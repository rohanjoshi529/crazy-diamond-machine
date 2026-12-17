#include "VintageLookAndFeel.h"

namespace CrazyDiamondMachine
{
    using Art::polar;

    namespace
    {
        juce::Rectangle<float> circle (juce::Point<float> c, float radius)
        {
            return juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (c);
        }

        juce::TextLayout layoutTooltip (const juce::String& text, juce::Colour colour)
        {
            juce::AttributedString s;
            s.setJustification (juce::Justification::centredLeft);
            s.append (text, Fonts::label (13.0f), colour);

            juce::TextLayout layout;
            layout.createLayoutWithBalancedLineLengths (s, 320.0f);
            return layout;
        }

        void pointer (juce::Graphics& g, juce::Point<float> c, float from, float to, float angle, juce::Colour colour, float thickness)
        {
            g.setColour (colour);
            g.drawLine (juce::Line<float> (polar (c, from, angle), polar (c, to, angle)), thickness);
        }

        void knurl (juce::Graphics& g, juce::Point<float> c, float inner, float outer, int count, juce::Colour colour)
        {
            g.setColour (colour);
            for (int i = 0; i < count; ++i)
            {
                const float a = (float) i * juce::MathConstants<float>::twoPi / (float) count;
                g.drawLine (juce::Line<float> (polar (c, inner, a), polar (c, outer, a)), 1.0f);
            }
        }
    }

    VintageLookAndFeel::VintageLookAndFeel (const Theme& t) : theme (t)
    {
        const auto onText = theme.accent.contrasting (1.0f);

        setColour (juce::ResizableWindow::backgroundColourId, theme.face);
        setColour (juce::Label::textColourId, theme.text);

        setColour (juce::TextButton::buttonColourId, theme.control);
        setColour (juce::TextButton::buttonOnColourId, theme.accent);
        setColour (juce::TextButton::textColourOffId, theme.controlText);
        setColour (juce::TextButton::textColourOnId, onText);

        setColour (juce::ComboBox::backgroundColourId, theme.control);
        setColour (juce::ComboBox::textColourId, theme.controlText);
        setColour (juce::ComboBox::outlineColourId, theme.sectionLine);
        setColour (juce::ComboBox::arrowColourId, theme.accent);

        setColour (juce::PopupMenu::backgroundColourId, theme.control.darker (0.25f));
        setColour (juce::PopupMenu::textColourId, theme.controlText);
        setColour (juce::PopupMenu::headerTextColourId, theme.accent);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, theme.accent);
        setColour (juce::PopupMenu::highlightedTextColourId, onText);

        setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xfff3e6c4));
        setColour (juce::TooltipWindow::textColourId, juce::Colour (0xff2a1d12));
        setColour (juce::TooltipWindow::outlineColourId, juce::Colour (0xff6b5236));

        setColour (juce::ScrollBar::thumbColourId, theme.accent);
        setColour (juce::Slider::rotarySliderFillColourId, theme.accent);
        setColour (juce::Slider::thumbColourId, theme.control);
        setColour (juce::Slider::trackColourId, theme.accent);
    }

    const Theme& VintageLookAndFeel::themeOf (juce::Component& component)
    {
        if (auto* vintage = dynamic_cast<VintageLookAndFeel*> (&component.getLookAndFeel()))
            return vintage->getTheme();

        return Themes::main();
    }

    //==============================================================================
    void VintageLookAndFeel::drawScale (juce::Graphics& g, juce::Point<float> c, float radius, float start, float end,
                                        juce::Slider& slider) const
    {
        const double range = slider.getMaximum() - slider.getMinimum();
        const double interval = slider.getInterval();
        const int steps = (interval >= 1.0 && range > 0.0) ? (int) std::lround (range / interval) : 0;

        g.setColour (theme.text.withAlpha (0.75f));

        if (steps > 0 && steps <= 12)
        {
            // Rotary switch: one dot per position.
            for (int i = 0; i <= steps; ++i)
            {
                const float a = start + (end - start) * (float) i / (float) steps;
                g.fillEllipse (circle (polar (c, radius * 0.95f, a), juce::jmax (1.0f, radius * 0.05f)));
            }
            return;
        }

        for (int i = 0; i <= 10; ++i)
        {
            const float a = start + (end - start) * (float) i / 10.0f;
            const bool major = (i % 5) == 0;
            g.drawLine (juce::Line<float> (polar (c, radius * (major ? 0.86f : 0.9f), a), polar (c, radius, a)), major ? 1.4f : 0.9f);
        }

        if (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0)
        {
            const float zero = (float) slider.valueToProportionOfLength (0.0);
            const float a = start + (end - start) * zero;
            g.fillEllipse (circle (polar (c, radius * 1.0f, a), juce::jmax (1.2f, radius * 0.07f)));
        }
    }

    void VintageLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                                               float start, float end, juce::Slider& slider)
    {
        const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
        const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 1.0f;
        if (r < 4.0f)
            return;

        const auto c = bounds.getCentre();
        const float angle = start + pos * (end - start);
        const bool hot = slider.isMouseOverOrDragging();

        drawScale (g, c, r, start, end, slider);

        // Drop shadow under every knob.
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (circle (c.translated (1.2f, 2.2f), r * 0.78f));

        switch (theme.knob)
        {
            case KnobStyle::Moog:
            {
                const float skirt = r * 0.78f, cap = skirt * 0.6f;
                g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff3d3d40), c.y - skirt, juce::Colour (0xff050505), c.y + skirt));
                g.fillEllipse (circle (c, skirt));
                knurl (g, c, skirt * 0.84f, skirt * 0.99f, 40, juce::Colours::white.withAlpha (0.12f));
                g.setColour (juce::Colours::black);
                g.drawEllipse (circle (c, skirt), 1.0f);

                g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f4f4), c.x - cap * 0.35f, c.y - cap * 0.45f,
                                                         juce::Colour (0xff7b7d82), c.x + cap, c.y + cap, true));
                g.fillEllipse (circle (c, cap));
                g.setColour (juce::Colours::black.withAlpha (0.6f));
                g.drawEllipse (circle (c, cap), 0.8f);

                pointer (g, c, cap * 1.05f, skirt * 0.95f, angle, juce::Colours::white, 2.0f);
                pointer (g, c, cap * 0.3f, cap * 0.92f, angle, juce::Colours::black.withAlpha (0.75f), 1.6f);
                break;
            }

            case KnobStyle::Ems:
            {
                const float body = r * 0.74f, cap = body * 0.56f;
                g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff434346), c.y - body, juce::Colour (0xff0b0b0c), c.y + body));
                g.fillEllipse (circle (c, body));
                g.setColour (juce::Colours::black);
                g.drawEllipse (circle (c, body), 1.0f);

                const auto stored = slider.getProperties()[capColourProperty];
                const auto capColour = stored.isVoid() ? theme.accent : juce::Colour ((juce::uint32) (juce::int64) stored);
                g.setGradientFill (juce::ColourGradient (capColour.brighter (0.35f), c.x - cap * 0.4f, c.y - cap * 0.4f,
                                                         capColour.darker (0.25f), c.x + cap, c.y + cap, true));
                g.fillEllipse (circle (c, cap));

                pointer (g, c, body * 0.2f, body * 0.96f, angle, juce::Colours::white, 2.2f);
                break;
            }

            case KnobStyle::Bakelite:
            {
                const float body = r * 0.8f;
                juce::Path fluted;
                for (int i = 0; i <= 96; ++i)
                {
                    const float a = (float) i * juce::MathConstants<float>::twoPi / 96.0f;
                    const auto p = polar (c, body * (0.93f + 0.07f * std::cos (12.0f * a)), a);
                    if (i == 0)
                        fluted.startNewSubPath (p);
                    else
                        fluted.lineTo (p);
                }
                fluted.closeSubPath();

                g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff8f0dc), c.x - body * 0.4f, c.y - body * 0.5f,
                                                         juce::Colour (0xffbfa67a), c.x + body, c.y + body, true));
                g.fillPath (fluted);
                g.setColour (juce::Colour (0xff6b4a2e).withAlpha (0.8f));
                g.strokePath (fluted, juce::PathStrokeType (0.9f));

                g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xfffbf5e6), c.y - body * 0.6f, juce::Colour (0xffd9c7a1), c.y + body * 0.6f));
                g.fillEllipse (circle (c, body * 0.6f));

                pointer (g, c, body * 0.15f, body * 0.9f, angle, juce::Colour (0xff4a2f1d), 2.4f);
                break;
            }

            case KnobStyle::ChickenHead:
            {
                const float skirt = r * 0.8f;
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff0f0f0), c.x - skirt * 0.5f, c.y - skirt * 0.6f,
                                                         juce::Colour (0xff7c7c80), c.x + skirt, c.y + skirt, true));
                g.fillEllipse (circle (c, skirt));
                g.setColour (juce::Colours::black.withAlpha (0.55f));
                g.drawEllipse (circle (c, skirt), 0.9f);

                const auto rotation = juce::AffineTransform::rotation (angle).translated (c);
                juce::Path head;
                head.addTriangle (-r * 0.24f, -r * 0.08f, r * 0.24f, -r * 0.08f, 0.0f, -r * 0.84f);
                juce::Path hub;
                hub.addEllipse (-r * 0.36f, -r * 0.36f, r * 0.72f, r * 0.72f);

                g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff3a3a3c), c.y - r, juce::Colour (0xff0a0a0a), c.y + r));
                g.fillPath (head, rotation);
                g.fillPath (hub, rotation);

                pointer (g, c, r * 0.15f, r * 0.76f, angle, juce::Colour (0xfff2ead8), 1.8f);
                break;
            }

            case KnobStyle::Pedal:
            {
                const float body = r * 0.72f;
                g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff303033), c.y - body, juce::Colour (0xff050505), c.y + body));
                g.fillEllipse (circle (c, body));
                knurl (g, c, body * 0.86f, body * 1.0f, 28, juce::Colours::white.withAlpha (0.16f));
                g.setColour (juce::Colour (0xff1b1b1d));
                g.fillEllipse (circle (c, body * 0.78f));
                g.setColour (juce::Colours::black);
                g.drawEllipse (circle (c, body), 1.0f);

                pointer (g, c, body * 0.3f, body * 0.96f, angle, juce::Colours::white, 2.0f);
                break;
            }

            case KnobStyle::Silver:
            default:
            {
                const float body = r * 0.74f;
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff3f3f3), c.x - body * 0.4f, c.y - body * 0.5f,
                                                         juce::Colour (0xff85888e), c.x + body, c.y + body, true));
                g.fillEllipse (circle (c, body));
                g.setColour (juce::Colours::black.withAlpha (0.08f));
                for (float k = 0.35f; k < 0.95f; k += 0.2f)
                    g.drawEllipse (circle (c, body * k), 0.7f);
                g.setColour (juce::Colours::black.withAlpha (0.55f));
                g.drawEllipse (circle (c, body), 0.9f);

                pointer (g, c, body * 0.22f, body * 0.92f, angle, juce::Colour (0xff141414), 2.0f);
                break;
            }
        }

        if (hot)
        {
            g.setColour (theme.accent.withAlpha (0.55f));
            g.drawEllipse (circle (c, r * 0.84f), 1.2f);
        }
    }

    void VintageLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                               float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle style,
                                               juce::Slider& slider)
    {
        if (style != juce::Slider::LinearVertical && style != juce::Slider::LinearHorizontal)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
            return;
        }

        const bool vertical = style == juce::Slider::LinearVertical;
        const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();

        const auto slot = vertical ? juce::Rectangle<float> (area.getCentreX() - 2.0f, area.getY(), 4.0f, area.getHeight())
                                   : juce::Rectangle<float> (area.getX(), area.getCentreY() - 2.0f, area.getWidth(), 4.0f);
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.fillRoundedRectangle (slot, 2.0f);

        // Value bar from zero (bipolar) or from the bottom / left.
        const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
        const float origin = bipolar ? (float) slider.getPositionOfValue (0.0) : (vertical ? area.getBottom() : area.getX());
        g.setColour (theme.accent.withAlpha (0.8f));
        if (vertical)
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom (slot.getX(), juce::jmin (origin, sliderPos), slot.getRight(), juce::jmax (origin, sliderPos)));
        else
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (origin, sliderPos), slot.getY(), juce::jmax (origin, sliderPos), slot.getBottom()));

        if (bipolar)
        {
            g.setColour (theme.text.withAlpha (0.6f));
            if (vertical)
                g.drawHorizontalLine ((int) origin, area.getX() + 2.0f, area.getRight() - 2.0f);
            else
                g.drawVerticalLine ((int) origin, area.getY() + 2.0f, area.getBottom() - 2.0f);
        }

        const auto thumb = vertical ? juce::Rectangle<float> (juce::jmin (area.getWidth() * 0.8f, 24.0f), 11.0f).withCentre ({ area.getCentreX(), sliderPos })
                                    : juce::Rectangle<float> (11.0f, juce::jmin (area.getHeight() * 0.8f, 24.0f)).withCentre ({ sliderPos, area.getCentreY() });
        g.setGradientFill (juce::ColourGradient::vertical (theme.control.brighter (0.35f), thumb.getY(), theme.control.darker (0.3f), thumb.getBottom()));
        g.fillRoundedRectangle (thumb, 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawRoundedRectangle (thumb, 2.0f, 0.8f);
        g.setColour (theme.controlText.withAlpha (0.9f));
        if (vertical)
            g.drawHorizontalLine ((int) thumb.getCentreY(), thumb.getX() + 2.0f, thumb.getRight() - 2.0f);
        else
            g.drawVerticalLine ((int) thumb.getCentreX(), thumb.getY() + 2.0f, thumb.getBottom() - 2.0f);
    }

    //==============================================================================
    void VintageLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                                                   bool isMouseOverButton, bool isButtonDown)
    {
        const auto r = button.getLocalBounds().toFloat().reduced (0.5f);
        auto base = backgroundColour;
        if (isButtonDown)
            base = base.darker (0.3f);
        else if (isMouseOverButton)
            base = base.brighter (0.15f);

        g.setGradientFill (juce::ColourGradient::vertical (base.brighter (0.15f), r.getY(), base.darker (0.25f), r.getBottom()));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (theme.sectionLine);
        g.drawRoundedRectangle (r, 3.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (isButtonDown ? 0.0f : 0.1f));
        g.drawLine (r.getX() + 3.0f, r.getY() + 1.5f, r.getRight() - 3.0f, r.getY() + 1.5f, 1.0f);
    }

    juce::Font VintageLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
    {
        return Fonts::label (juce::jmin (14.0f, (float) buttonHeight * 0.55f));
    }

    void VintageLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
    {
        const auto r = juce::Rectangle<float> ((float) width, (float) height).reduced (0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, 3.0f, 1.0f);

        const float ax = (float) width - 10.0f, ay = (float) height * 0.5f;
        juce::Path arrow;
        arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId).withAlpha (box.isEnabled() ? 1.0f : 0.4f));
        g.fillPath (arrow);
    }

    juce::Font VintageLookAndFeel::getComboBoxFont (juce::ComboBox& box)
    {
        return Fonts::label (juce::jmin (14.0f, (float) box.getHeight() * 0.6f));
    }

    void VintageLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
    {
        label.setBounds (4, 1, box.getWidth() - 20, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    juce::Font VintageLookAndFeel::getLabelFont (juce::Label& label)
    {
        if (label.getProperties().contains (keepFontProperty))
            return label.getFont();

        if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr) // slider value boxes
            return Fonts::label (juce::jmin (12.0f, (float) label.getHeight() * 0.8f));

        return Fonts::label (label.getFont().getHeight());
    }

    juce::Font VintageLookAndFeel::getPopupMenuFont()
    {
        return Fonts::label (15.0f);
    }

    void VintageLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
    {
        g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
        g.setColour (theme.sectionLine);
        g.drawRect (0, 0, width, height, 1);
    }

    //==============================================================================
    juce::Rectangle<int> VintageLookAndFeel::getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                                               juce::Rectangle<int> parentArea)
    {
        const auto layout = layoutTooltip (tipText, juce::Colours::black);
        const int w = (int) (layout.getWidth() + 18.0f);
        const int h = (int) (layout.getHeight() + 12.0f);

        return juce::Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
                                     screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6) : screenPos.y + 6, w, h)
            .constrainedWithin (parentArea);
    }

    void VintageLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height)
    {
        const auto r = juce::Rectangle<float> ((float) width, (float) height);
        g.setColour (findColour (juce::TooltipWindow::backgroundColourId));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (findColour (juce::TooltipWindow::outlineColourId));
        g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);

        layoutTooltip (text, findColour (juce::TooltipWindow::textColourId)).draw (g, r.reduced (9.0f, 6.0f));
    }

    void VintageLookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height,
                                            bool vertical, int thumbStart, int thumbSize, bool isMouseOver, bool isMouseDown)
    {
        const auto track = juce::Rectangle<int> (x, y, width, height).toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillRoundedRectangle (track.reduced (2.0f), 3.0f);

        if (thumbSize <= 0)
            return;

        const auto thumb = vertical ? juce::Rectangle<float> ((float) x, (float) thumbStart, (float) width, (float) thumbSize)
                                    : juce::Rectangle<float> ((float) thumbStart, (float) y, (float) thumbSize, (float) height);
        g.setColour (theme.accent.withAlpha (isMouseDown ? 0.9f : (isMouseOver ? 0.75f : 0.55f)));
        g.fillRoundedRectangle (thumb.reduced (2.5f), 3.0f);
    }

    void VintageLookAndFeel::drawCornerResizer (juce::Graphics& g, int w, int h, bool isMouseOver, bool isMouseDragging)
    {
        g.setColour (theme.accent.withAlpha (isMouseDragging ? 1.0f : (isMouseOver ? 0.85f : 0.55f)));
        for (float k = 0.25f; k < 1.0f; k += 0.25f)
            g.drawLine ((float) w * k, (float) h, (float) w, (float) h * k, 1.4f);
    }
}
