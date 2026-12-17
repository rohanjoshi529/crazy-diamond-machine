#include "GuitarPanel.h"
#include "engines/GuitarEngine.h"

namespace CrazyDiamondMachine
{
    namespace
    {
        void drawFootswitch (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool hovering, const Theme& t)
        {
            const auto led = juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ r.getCentreX(), r.getY() + 8.0f });
            Art::lamp (g, led, t.lamp, on);

            const float d = juce::jmin (r.getWidth() * 0.6f, r.getHeight() - 22.0f);
            const auto outer = juce::Rectangle<float> (d, d).withCentre ({ r.getCentreX(), r.getY() + 18.0f + d * 0.5f });
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillEllipse (outer.translated (1.5f, 2.5f));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f4f4), outer.getX(), outer.getY(), juce::Colour (0xff66666a),
                                                     outer.getRight(), outer.getBottom(), false));
            g.fillEllipse (outer);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawEllipse (outer, 1.0f);
            const auto inner = outer.reduced (d * 0.2f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff98989e), inner.getX(), inner.getY(), juce::Colour (0xffeaeaec),
                                                     inner.getRight(), inner.getBottom(), false));
            g.fillEllipse (inner);

            if (hovering)
            {
                g.setColour (t.accent.withAlpha (0.7f));
                g.drawEllipse (outer.expanded (2.0f), 1.2f);
            }
        }
    }

    Section* GuitarPanel::pedal (const juce::String& title, juce::Colour colour, const juce::String& footKey,
                                 std::vector<juce::Component*> knobs, int columns)
    {
        markUsed (footKey);
        auto& param = parameter (footKey);
        const auto theme = lnf.getTheme();

        const auto range = param.getNormalisableRange();
        const float defaultValue = param.convertFrom0to1 (param.getDefaultValue());
        const float onValue = defaultValue > 1.0e-4f ? defaultValue : range.start + (range.end - range.start) * 0.5f;

        auto* footswitch = own (std::make_unique<AmountToggle> (
            param, onValue,
            [theme] (juce::Graphics& g, juce::Rectangle<float> r, float v, bool hovering) { drawFootswitch (g, r, v > 1.0e-4f, hovering, theme); },
            [this, footKey, title] (float v)
            {
                return title + " pedal: " + (v > 1.0e-4f ? "on" : "off") + ".\nStomp (click) to switch it on or off; it toggles "
                     + shortParameterName (parameter (footKey)) + " between zero and its last setting. Drag up or down to set it.";
            }));

        auto* s = section (title, columns);
        for (auto* k : knobs)
        {
            if (auto* knobControl = dynamic_cast<Knob*> (k))
                knobControl->setValueColour (juce::Colour (0xfff6ead0)); // readable on every pedal colour
            s->add (k);
        }
        s->add (footswitch);

        s->background = [colour, title, theme] (juce::Graphics& g, juce::Rectangle<float> r)
        {
            auto body = r.reduced (3.0f);
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillRoundedRectangle (body.translated (2.0f, 3.0f), 10.0f);
            g.setGradientFill (juce::ColourGradient (colour.brighter (0.2f), body.getX(), body.getY(), colour.darker (0.4f), body.getRight(), body.getBottom(), false));
            g.fillRoundedRectangle (body, 10.0f);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawRoundedRectangle (body, 10.0f, 1.2f);
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            g.drawRoundedRectangle (body.reduced (2.0f), 8.0f, 1.0f);

            g.setColour (theme.text);
            g.setFont (Fonts::engraved (14.0f));
            g.drawFittedText (title.toUpperCase(), body.removeFromTop (24.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);

            for (auto p : { r.getTopLeft().translated (10.0f, 10.0f), r.getTopRight().translated (-10.0f, 10.0f),
                            r.getBottomLeft().translated (10.0f, -10.0f), r.getBottomRight().translated (-10.0f, -10.0f) })
                Art::screw (g, p, 3.0f);
        };

        s->customLayout = [knobs, footswitch, columns] (juce::Rectangle<int> area)
        {
            footswitch->setBounds (area.removeFromBottom (72).reduced (6, 0));
            const int rows = juce::jmax (1, ((int) knobs.size() + columns - 1) / columns);
            const int cw = area.getWidth() / columns;
            const int ch = juce::jmin (area.getHeight() / rows, cellH + 6);
            for (size_t i = 0; i < knobs.size(); ++i)
                knobs[i]->setBounds (area.getX() + (int) i % columns * cw, area.getY() + (int) i / columns * ch, cw, ch);
        };

        return s;
    }

    GuitarPanel::GuitarPanel (juce::AudioProcessorValueTreeState& s, int layerIndex)
        : EnginePanel (s, GuitarEngine::paramIdPrefix (layerIndex), "gt", Themes::guitar())
    {
        amp = section ("Amp", 8, { knob ("ampGain", "Gain"), knob ("bass", "Bass"), knob ("middle", "Middle"), knob ("treble", "Treble"),
                                   knob ("presence", "Presence"), knob ("master", "Master"), control ("cabinet", "4x12 Cab"), knob ("level", "Level") });
        amp->background = [theme = lnf.getTheme()] (juce::Graphics& g, juce::Rectangle<float> r)
        {
            // Tolex box with gold piping and a dark faceplate.
            auto box = r.reduced (2.0f);
            g.setColour (juce::Colour (0xff121212));
            g.fillRoundedRectangle (box, 6.0f);
            g.setColour (juce::Colours::white.withAlpha (0.03f));
            for (float x = box.getX() - box.getHeight(); x < box.getRight(); x += 4.0f)
                g.drawLine (x, box.getBottom(), x + box.getHeight(), box.getY(), 1.0f);
            g.setColour (juce::Colour (0xffc9a24a));
            g.drawRoundedRectangle (box.reduced (4.0f), 5.0f, 1.2f);

            const auto plate = box.reduced (9.0f).withTrimmedTop (16.0f);
            g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff2c2c2f), plate.getY(), juce::Colour (0xff1a1a1c), plate.getBottom()));
            g.fillRoundedRectangle (plate, 3.0f);

            g.setColour (juce::Colour (0xffc9a24a));
            g.setFont (Fonts::engraved (13.0f));
            g.drawText ("VALVE AMP", box.reduced (14.0f, 4.0f).withHeight (18.0f), juce::Justification::centredLeft);
            Art::lamp (g, juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ box.getRight() - 20.0f, box.getY() + 13.0f }), theme.lamp, true);
        };

        guitar = section ("Guitar", 6, { knob ("pickup", "Pickup"), knob ("pickPosition", "Pick Pos"), knob ("pickBrightness", "Pick Tone"),
                                         knob ("sustain", "Sustain"), knob ("damping", "Damping"), knob ("body", "Body") });

        playing = section ("Playing", 7, { knob ("pickMode", "Pick Mode"), knob ("glide", "Slide Time"), knob ("bendRange", "Bend Range"),
                                           knob ("vibratoRate", "Vib Rate"), knob ("vibratoDepth", "Vib Depth"), knob ("wheelVibrato", "Wheel > Vib"),
                                           knob ("aftertouchVibrato", "AT > Vib") });

        shineOnButton.setTooltip ("Loads the Shine On lead settings into this layer's guitar.");
        wywhButton.setTooltip ("Loads the Wish You Were Here settings into this layer's guitar.");
        shineOnButton.onClick = [this, layerIndex] { GuitarEngine::applyPreset (state, layerIndex, Guitar::Preset::ShineOn); };
        wywhButton.onClick = [this, layerIndex] { GuitarEngine::applyPreset (state, layerIndex, Guitar::Preset::WishYouWereHere); };
        hint.setText ("Overlap notes to slide, detach to pick. Bend wheel bends the string, mod wheel or aftertouch adds finger vibrato.",
                      juce::dontSendNotification);
        hint.setFont (juce::FontOptions (12.0f));
        hint.setJustificationType (juce::Justification::topLeft);
        hint.setTooltip ("How to play the guitar engine from a keyboard.");

        presets = section ("Starting Points", 2, { &shineOnButton, &wywhButton, &hint });
        presets->customLayout = [this] (juce::Rectangle<int> area)
        {
            auto row = area.removeFromTop (28);
            shineOnButton.setBounds (row.removeFromLeft (row.getWidth() / 2 - 3));
            row.removeFromLeft (6);
            wywhButton.setBounds (row);
            area.removeFromTop (4);
            hint.setBounds (area);
        };

        compressor = pedal ("Compressor", juce::Colour (0xff245a9c), "compressor", { knob ("compressor", "Sustain") }, 1);
        bloom = pedal ("Feedback", juce::Colour (0xff5e2d7d), "bloom", { knob ("bloom", "Bloom"), knob ("bloomTime", "Time"), knob ("bloomHarmonic", "Harmonic") }, 2);
        drive = pedal ("Drive", juce::Colour (0xffb5541c), "drive", { knob ("driveType", "Type"), knob ("drive", "Drive"), knob ("driveTone", "Tone") }, 2);
        echo = pedal ("Tape Echo", juce::Colour (0xff3e6b4c), "echoMix", { knob ("echoSync", "Sync"), knob ("echoTime", "Time"), knob ("echoFeedback", "Repeats"),
                                                                             knob ("echoMix", "Mix"), knob ("echoWow", "Wow"), knob ("echoTone", "Tone") }, 3);
        reverb = pedal ("Reverb", juce::Colour (0xff5d636b), "reverbMix", { knob ("reverbMix", "Mix"), knob ("reverbSize", "Size") }, 2);

        finishConstruction();
    }

    int GuitarPanel::getContentHeight() const
    {
        return headerHeight + gap + sectionHeight (1) + gap + sectionHeight (1) + gap + pedalHeight;
    }

    void GuitarPanel::layoutContent (juce::Rectangle<int> area)
    {
        header = area.removeFromTop (headerHeight);
        area.removeFromTop (gap);
        layoutRow (area.removeFromTop (sectionHeight (1)), { amp, guitar });
        area.removeFromTop (gap);
        layoutRow (area.removeFromTop (sectionHeight (1)), { playing, presets }, { 7.0f, 5.0f });
        area.removeFromTop (gap);
        layoutRow (area.removeFromTop (pedalHeight), { compressor, bloom, drive, echo, reverb }, { 1.4f, 2.0f, 2.0f, 3.0f, 2.0f }, 12);
    }

    void GuitarPanel::paintBackground (juce::Graphics& g)
    {
        const auto& t = lnf.getTheme();
        const auto bounds = getLocalBounds().toFloat();
        g.fillAll (t.face);

        // Carpet texture and aluminium rails.
        g.setColour (juce::Colours::white.withAlpha (0.025f));
        for (float x = -bounds.getHeight(); x < bounds.getWidth(); x += 5.0f)
            g.drawLine (x, bounds.getBottom(), x + bounds.getHeight(), 0.0f, 1.0f);

        Art::brushedMetal (g, bounds.withHeight (6.0f), juce::Colour (0xffa9adb3));
        Art::brushedMetal (g, bounds.withTrimmedTop (bounds.getHeight() - 6.0f), juce::Colour (0xffa9adb3));

        if (! header.isEmpty())
        {
            g.setColour (t.text);
            g.setFont (Fonts::engraved (22.0f));
            g.drawText ("GUITAR RIG", header.toFloat().withTrimmedLeft (6.0f), juce::Justification::centredLeft);
            g.setColour (t.text.withAlpha (0.6f));
            g.setFont (Fonts::label (12.0f));
            g.drawText ("Single-coil lead into stompboxes, a valve amp and tape echo", header.toFloat().withTrimmedLeft (190.0f),
                        juce::Justification::centredLeft);
        }
    }
}
