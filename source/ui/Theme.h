#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace CrazyDiamondMachine
{
    enum class KnobStyle
    {
        Moog,        // black knurled skirt, aluminium cap (Analog)
        Ems,         // black knob with a coloured cap (EMS)
        Bakelite,    // cream fluted knob (Tapes)
        ChickenHead, // pointer knob on a chrome skirt (Combo Keys, master)
        Pedal,       // small black stompbox knob (Guitar)
        Silver       // machined aluminium (Rhythm Box, effects)
    };

    enum class SwitchStyle
    {
        Lamp,       // push button with an indicator lamp
        Rocker,     // two-way rocker
        Tab,        // organ stop tab, caption printed on it
        Footswitch, // chrome stomp switch with an LED
        Pad         // square step pad that lights up
    };

    /** Colours and control styles of one panel. Everything is drawn as vectors from these. */
    struct Theme
    {
        KnobStyle knob = KnobStyle::Silver;
        SwitchStyle toggle = SwitchStyle::Lamp;
        juce::Colour face;        // panel background
        juce::Colour text;        // captions on the face
        juce::Colour sectionLine; // section frames and title rules
        juce::Colour accent;      // selections, values while editing
        juce::Colour lamp;        // lit indicators
        juce::Colour control;     // button, combo and pad bodies
        juce::Colour controlText;
        bool engravedTitles = false; // section titles in engraved capitals instead of the display serif
    };

    namespace Themes
    {
        const Theme& main();
        const Theme& analog();
        const Theme& ems();
        const Theme& tapes();
        const Theme& combo();
        const Theme& guitar();
        const Theme& rhythm();
        const Theme& effects();
    }

    /**
        Typefaces chosen from what the system already has, in the spirit of early-70s prog
        sleeves. No font files are bundled; each falls back to the system default.
    */
    namespace Fonts
    {
        juce::Font display (float height, bool italic = false); // storybook serif (Genesis-era covers)
        juce::Font label (float height, bool bold = false);     // clean geometric sans (Floyd-era sleeves)
        juce::Font engraved (float height);                     // engraved capitals (Tull-era posters)

        float textWidth (const juce::Font&, const juce::String&);
    }

    /** Vector art shared by the panels. Nothing here is a copy of a real product's artwork. */
    namespace Art
    {
        void wood (juce::Graphics&, juce::Rectangle<float>, juce::Colour base, int seed, bool grainRunsVertically);
        void brushedMetal (juce::Graphics&, juce::Rectangle<float>, juce::Colour base);
        void screw (juce::Graphics&, juce::Point<float> centre, float radius);
        void lamp (juce::Graphics&, juce::Rectangle<float>, juce::Colour colour, bool lit);
        void diamond (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
        void tapeReel (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour body, juce::Colour tape);

        /** Section frame with its title set into the top rule. */
        void sectionFrame (juce::Graphics&, juce::Rectangle<float>, const juce::String& title, const Theme&);

        /** The point at a JUCE rotary angle (0 = 12 o'clock, clockwise) and radius. */
        juce::Point<float> polar (juce::Point<float> centre, float radius, float angle);
    }
}
