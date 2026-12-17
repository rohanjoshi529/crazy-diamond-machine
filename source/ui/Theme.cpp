#include "Theme.h"
#include <cmath>
#include <initializer_list>

namespace CrazyDiamondMachine
{
    //==============================================================================
    namespace Themes
    {
        namespace
        {
            Theme make (KnobStyle knob, SwitchStyle toggle, juce::uint32 face, juce::uint32 text, juce::uint32 line,
                        juce::uint32 accent, juce::uint32 lamp, juce::uint32 control, juce::uint32 controlText, bool engraved = false)
            {
                Theme t;
                t.knob = knob;
                t.toggle = toggle;
                t.face = juce::Colour (face);
                t.text = juce::Colour (text);
                t.sectionLine = juce::Colour (line);
                t.accent = juce::Colour (accent);
                t.lamp = juce::Colour (lamp);
                t.control = juce::Colour (control);
                t.controlText = juce::Colour (controlText);
                t.engravedTitles = engraved;
                return t;
            }
        }

        // Espresso and parchment with gold: the frame around everything.
        const Theme& main()
        {
            static const Theme t = make (KnobStyle::ChickenHead, SwitchStyle::Rocker, 0xff1b1512, 0xffe8d9b5, 0xff6b5236,
                                         0xffd9a441, 0xffffa040, 0xff2e241d, 0xffe8d9b5);
            return t;
        }

        // Brushed aluminium face, black knobs, walnut cheeks.
        const Theme& analog()
        {
            static const Theme t = make (KnobStyle::Moog, SwitchStyle::Rocker, 0xffc3c6cb, 0xff141414, 0xff2b2b2b,
                                         0xffb8321f, 0xffff4a2a, 0xff1d1d1f, 0xffeeeeee);
            return t;
        }

        // Off-white panel, black print, coloured knob caps.
        const Theme& ems()
        {
            static const Theme t = make (KnobStyle::Ems, SwitchStyle::Lamp, 0xffe7e3d8, 0xff161616, 0xff1e1e1e,
                                         0xff1f5fa8, 0xffe5392b, 0xff2b2b2d, 0xfff2f2f2);
            return t;
        }

        // Cream and brown.
        const Theme& tapes()
        {
            static const Theme t = make (KnobStyle::Bakelite, SwitchStyle::Rocker, 0xffeee1c3, 0xff4a2f1d, 0xff7a5537,
                                         0xff8b4a24, 0xffffb347, 0xff5a3a24, 0xfff4e9d0);
            return t;
        }

        // Burgundy cabinet, cream print, gold trim.
        const Theme& combo()
        {
            static const Theme t = make (KnobStyle::ChickenHead, SwitchStyle::Tab, 0xff3a1d17, 0xfff1e2c0, 0xffb8935a,
                                         0xffd8b15e, 0xffff6a3d, 0xff26120e, 0xfff1e2c0);
            return t;
        }

        // Pedalboard.
        const Theme& guitar()
        {
            static const Theme t = make (KnobStyle::Pedal, SwitchStyle::Footswitch, 0xff222225, 0xffeae6dd, 0xff58585f,
                                         0xffe0632e, 0xffff3b2f, 0xff151517, 0xffeae6dd, true);
            return t;
        }

        // Seventies drum machine: dark brown, orange pads.
        const Theme& rhythm()
        {
            static const Theme t = make (KnobStyle::Silver, SwitchStyle::Lamp, 0xff2e2620, 0xfff0e0c0, 0xff8a6a46,
                                         0xffff8c1a, 0xffffa31a, 0xff43362c, 0xfff0e0c0);
            return t;
        }

        // Rack of effects units: dark steel.
        const Theme& effects()
        {
            static const Theme t = make (KnobStyle::Silver, SwitchStyle::Lamp, 0xff2a2c30, 0xffe6dcc6, 0xff5c5f66,
                                         0xffd9a441, 0xffffb030, 0xff1d1f22, 0xffe6dcc6, true);
            return t;
        }
    }

    //==============================================================================
    namespace Fonts
    {
        namespace
        {
            juce::String pick (std::initializer_list<const char*> names, const juce::String& fallback)
            {
                static const juce::StringArray installed = juce::Font::findAllTypefaceNames();

                for (auto* name : names)
                    if (installed.contains (name, true))
                        return name;

                return fallback;
            }

            const juce::String& displayName()
            {
                static const juce::String name = pick ({ "Baskerville", "Baskerville Old Face", "Palatino", "Palatino Linotype",
                                                         "Book Antiqua", "Georgia" },
                                                       juce::Font::getDefaultSerifFontName());
                return name;
            }

            const juce::String& labelName()
            {
                static const juce::String name = pick ({ "Futura", "Century Gothic", "Avenir Next", "Gill Sans", "Gill Sans MT",
                                                         "Trebuchet MS" },
                                                       juce::Font::getDefaultSansSerifFontName());
                return name;
            }

            const juce::String& engravedName()
            {
                static const juce::String name = pick ({ "Copperplate", "Copperplate Gothic Bold", "Copperplate Gothic Light",
                                                         "Optima", "Perpetua Titling MT" },
                                                       displayName());
                return name;
            }
        }

        juce::Font display (float height, bool italic)
        {
            return juce::Font (juce::FontOptions (displayName(), height, italic ? juce::Font::italic : juce::Font::plain));
        }

        juce::Font label (float height, bool bold)
        {
            return juce::Font (juce::FontOptions (labelName(), height, bold ? juce::Font::bold : juce::Font::plain));
        }

        juce::Font engraved (float height)
        {
            return juce::Font (juce::FontOptions (engravedName(), height, juce::Font::plain));
        }

        float textWidth (const juce::Font& font, const juce::String& text)
        {
            juce::GlyphArrangement glyphs;
            glyphs.addLineOfText (font, text, 0.0f, 0.0f);
            return glyphs.getBoundingBox (0, -1, true).getWidth();
        }
    }

    //==============================================================================
    namespace Art
    {
        juce::Point<float> polar (juce::Point<float> centre, float radius, float angle)
        {
            return { centre.x + radius * std::sin (angle), centre.y - radius * std::cos (angle) };
        }

        void wood (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour base, int seed, bool vertical)
        {
            if (r.isEmpty())
                return;

            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (r.getSmallestIntegerContainer());

            g.setGradientFill (juce::ColourGradient (base.brighter (0.18f), r.getX(), r.getY(), base.darker (0.3f),
                                                     vertical ? r.getRight() : r.getX(), vertical ? r.getY() : r.getBottom(), false));
            g.fillRect (r);

            juce::Random rng (seed);
            const float length = vertical ? r.getHeight() : r.getWidth();
            const float across = vertical ? r.getWidth() : r.getHeight();
            const int lines = juce::jmax (6, (int) (across / 2.2f));

            for (int i = 0; i < lines; ++i)
            {
                const float position = across * ((float) i + rng.nextFloat() * 0.8f) / (float) lines;
                const float amplitude = 0.5f + rng.nextFloat() * 2.8f;
                const float frequency = 0.004f + rng.nextFloat() * 0.012f;
                const float phase = rng.nextFloat() * juce::MathConstants<float>::twoPi;

                juce::Path grain;
                for (float t = 0.0f; t <= length + 8.0f; t += 8.0f)
                {
                    const float offset = position + amplitude * std::sin (t * frequency + phase)
                                       + 0.5f * amplitude * std::sin (t * frequency * 3.1f + 2.0f * phase);
                    const juce::Point<float> p = vertical ? juce::Point<float> (r.getX() + offset, r.getY() + t)
                                                          : juce::Point<float> (r.getX() + t, r.getY() + offset);
                    if (t == 0.0f)
                        grain.startNewSubPath (p);
                    else
                        grain.lineTo (p);
                }

                const auto colour = rng.nextBool() ? base.darker (0.6f) : base.brighter (0.3f);
                g.setColour (colour.withAlpha (0.10f + rng.nextFloat() * 0.18f));
                g.strokePath (grain, juce::PathStrokeType (0.6f + rng.nextFloat() * 1.3f));
            }
        }

        void brushedMetal (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour base)
        {
            if (r.isEmpty())
                return;

            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (r.getSmallestIntegerContainer());

            g.setGradientFill (juce::ColourGradient::vertical (base.brighter (0.14f), r.getY(), base.darker (0.12f), r.getBottom()));
            g.fillRect (r);

            juce::Random rng (11);
            for (float y = r.getY(); y < r.getBottom(); y += 1.5f)
            {
                g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (rng.nextFloat() * 0.06f));
                g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
            }
        }

        void screw (juce::Graphics& g, juce::Point<float> c, float radius)
        {
            const auto r = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (c);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe6e6e6), r.getX(), r.getY(),
                                                     juce::Colour (0xff6d6d6d), r.getRight(), r.getBottom(), false));
            g.fillEllipse (r);
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.drawEllipse (r, 0.8f);
            g.drawLine (c.x - radius * 0.65f, c.y + radius * 0.25f, c.x + radius * 0.65f, c.y - radius * 0.25f, 1.2f);
        }

        void lamp (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour colour, bool lit)
        {
            const auto c = r.getCentre();
            const float radius = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;

            if (lit)
            {
                g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.55f), c.x, c.y, colour.withAlpha (0.0f),
                                                         c.x + radius * 2.0f, c.y, true));
                g.fillEllipse (r.expanded (radius));
                g.setGradientFill (juce::ColourGradient (colour.brighter (0.8f), c.x - radius * 0.3f, c.y - radius * 0.3f,
                                                         colour, c.x + radius, c.y + radius, true));
            }
            else
            {
                g.setGradientFill (juce::ColourGradient (colour.darker (0.9f).withMultipliedSaturation (0.6f), c.x - radius * 0.3f,
                                                         c.y - radius * 0.3f, colour.darker (2.5f), c.x + radius, c.y + radius, true));
            }

            g.fillEllipse (r);
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.drawEllipse (r, 0.8f);
            g.setColour (juce::Colours::white.withAlpha (lit ? 0.6f : 0.2f));
            g.fillEllipse (juce::Rectangle<float> (radius * 0.6f, radius * 0.45f).withCentre ({ c.x - radius * 0.3f, c.y - radius * 0.4f }));
        }

        void diamond (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour colour)
        {
            const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
            const float girdle = y + h * 0.33f;
            const juce::Point<float> tableLeft (x + w * 0.25f, y), tableMid (x + w * 0.5f, y), tableRight (x + w * 0.75f, y);
            const juce::Point<float> tip (x + w * 0.5f, y + h);
            juce::Point<float> rim[5];
            for (int i = 0; i < 5; ++i)
                rim[i] = { x + w * (float) i * 0.25f, girdle };

            juce::Path outline;
            outline.startNewSubPath (tableLeft);
            outline.lineTo (tableRight);
            outline.lineTo (rim[4]);
            outline.lineTo (tip);
            outline.lineTo (rim[0]);
            outline.closeSubPath();

            g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.45f), x, y, colour.withAlpha (0.05f), x + w, y + h, false));
            g.fillPath (outline);

            juce::Path facets;
            facets.startNewSubPath (rim[0]);
            facets.lineTo (rim[4]);
            facets.startNewSubPath (tableLeft);  facets.lineTo (rim[1]);  facets.lineTo (tableMid);
            facets.lineTo (rim[3]);              facets.lineTo (tableRight);
            facets.startNewSubPath (tableLeft);  facets.lineTo (rim[2]);  facets.lineTo (tableRight);
            for (int i = 1; i < 4; ++i)
            {
                facets.startNewSubPath (rim[i]);
                facets.lineTo (tip);
            }

            g.setColour (colour.withAlpha (0.7f));
            g.strokePath (facets, juce::PathStrokeType (0.8f));
            g.setColour (colour);
            g.strokePath (outline, juce::PathStrokeType (1.5f, juce::PathStrokeType::mitered));

            // A small four-point glint.
            const juce::Point<float> s (x + w * 0.86f, y + h * 0.08f);
            const float k = w * 0.16f;
            juce::Path glint;
            glint.startNewSubPath (s.x, s.y - k);
            glint.quadraticTo (s.x, s.y, s.x + k, s.y);
            glint.quadraticTo (s.x, s.y, s.x, s.y + k);
            glint.quadraticTo (s.x, s.y, s.x - k, s.y);
            glint.quadraticTo (s.x, s.y, s.x, s.y - k);
            g.setColour (colour.brighter (0.6f));
            g.fillPath (glint);
        }

        void tapeReel (juce::Graphics& g, juce::Point<float> c, float radius, juce::Colour body, juce::Colour tape)
        {
            const auto circle = [c] (float rad) { return juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (c); };

            g.setColour (tape);
            g.fillEllipse (circle (radius * 0.74f));

            juce::Path flange;
            flange.addEllipse (circle (radius));
            for (int i = 0; i < 3; ++i)
            {
                const float a = (float) i * juce::MathConstants<float>::twoPi / 3.0f;
                const auto hole = polar (c, radius * 0.5f, a);
                flange.addEllipse (juce::Rectangle<float> (radius * 0.5f, radius * 0.5f).withCentre (hole));
            }
            flange.setUsingNonZeroWinding (false);

            g.setColour (body.withAlpha (0.92f));
            g.fillPath (flange);
            g.setColour (body.darker (0.6f));
            g.strokePath (flange, juce::PathStrokeType (1.0f));

            g.setColour (body.darker (0.3f));
            g.fillEllipse (circle (radius * 0.16f));
            g.setColour (body.brighter (0.4f));
            g.drawEllipse (circle (radius * 0.16f), 1.0f);
        }

        void sectionFrame (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, const Theme& t)
        {
            const auto font = t.engravedTitles ? Fonts::engraved (13.0f) : Fonts::display (15.0f, true);
            const float lineY = r.getY() + 11.0f;
            float gap = title.isEmpty() ? 0.0f : Fonts::textWidth (font, title) + 14.0f;
            gap = juce::jmin (gap, r.getWidth() - 20.0f);

            const float cx = r.getCentreX();
            const float x0 = r.getX() + 0.5f, x1 = r.getRight() - 0.5f, y0 = lineY, y1 = r.getBottom() - 0.5f, k = 5.0f;

            juce::Path p;
            p.startNewSubPath (cx - gap * 0.5f, y0);
            p.lineTo (x0 + k, y0);
            p.quadraticTo (x0, y0, x0, y0 + k);
            p.lineTo (x0, y1 - k);
            p.quadraticTo (x0, y1, x0 + k, y1);
            p.lineTo (x1 - k, y1);
            p.quadraticTo (x1, y1, x1, y1 - k);
            p.lineTo (x1, y0 + k);
            p.quadraticTo (x1, y0, x1 - k, y0);
            p.lineTo (cx + gap * 0.5f, y0);

            g.setColour (t.sectionLine);
            g.strokePath (p, juce::PathStrokeType (1.2f));

            if (title.isNotEmpty())
            {
                g.setColour (t.text);
                g.setFont (font);
                g.drawFittedText (title, juce::Rectangle<float> (cx - gap * 0.5f, r.getY(), gap, 22.0f).toNearestInt(),
                                  juce::Justification::centred, 1, 0.7f);
            }
        }
    }
}
