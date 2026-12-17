#include "AnalogPanel.h"
#include "engines/AnalogEngine.h"

namespace CrazyDiamondMachine
{
    AnalogPanel::AnalogPanel (juce::AudioProcessorValueTreeState& s, int layerIndex)
        : EnginePanel (s, AnalogEngine::paramIdPrefix (layerIndex), "an", Themes::analog())
    {
        model = choices ("model", 3);
        addAndMakeVisible (*model);

        controllers = section ("Controllers", 2, { knob ("glide", "Glide"), knob ("bendRange", "Bend Range"),
                                                   control ("legato", "Legato"), control ("arpSoloist", "Pro Soloist"),
                                                   nullptr, nullptr });

        oscillators = section ("Oscillator Bank", 4, { knob ("osc1Wave", "Osc 1 Wave"), knob ("pulseWidth", "Pulse Width"), knob ("pwmAmount", "PWM"), control ("sync", "Sync 2 > 1"),
                                                       knob ("osc2Wave", "Osc 2 Wave"), knob ("osc2Semi", "Osc 2 Semi"), knob ("osc2Fine", "Osc 2 Fine"), nullptr,
                                                       knob ("osc3Wave", "Osc 3 Wave"), knob ("osc3Semi", "Osc 3 Semi"), knob ("osc3Fine", "Osc 3 Fine"), nullptr });

        mixer = section ("Mixer", 2, { knob ("osc1Level", "Osc 1"), nullptr,
                                       knob ("osc2Level", "Osc 2"), knob ("noiseLevel", "Noise"),
                                       knob ("osc3Level", "Osc 3"), nullptr });

        modifiers = section ("Modifiers", 5, { knob ("cutoff", "Cutoff"), knob ("resonance", "Emphasis"), knob ("filterEnvAmount", "Contour Amt"), knob ("keyTrack", "Key Track"), knob ("drive", "Drive"),
                                               knob ("fAttack", "Filt Attack"), knob ("fDecay", "Filt Decay"), knob ("fSustain", "Filt Sustain"), knob ("fRelease", "Filt Release"), control ("miniDecayRelease", "Decay Switch"),
                                               knob ("aAttack", "Amp Attack"), knob ("aDecay", "Amp Decay"), knob ("aSustain", "Amp Sustain"), knob ("aRelease", "Amp Release"), nullptr });

        output = section ("Output", 1, { knob ("level", "Volume"), knob ("age", "Age"), knob ("slop", "Slop") });

        modulation = section ("Modulation", 5, { knob ("lfo1Rate", "LFO 1 Rate"), knob ("lfo1Shape", "LFO 1 Shape"), knob ("lfo1Pitch", "LFO 1 > Pitch"), knob ("lfo1Cutoff", "LFO 1 > Filter"), nullptr,
                                                 knob ("lfo2Rate", "LFO 2 Rate"), knob ("lfo2Shape", "LFO 2 Shape"), knob ("lfo2Pitch", "LFO 2 > Pitch"), knob ("lfo2Cutoff", "LFO 2 > Filter"), knob ("lfo2Amp", "LFO 2 > Amp") });

        polyMod = section ("Poly-Mod & Voices", 4, { knob ("voices", "Voices"), control ("unison", "Unison"), knob ("unisonDetune", "Detune"), control ("pmToFilter", "PM > Filter"),
                                                     knob ("pmFilterEnv", "PM Filt Env"), knob ("pmOscB", "PM Osc B"), control ("pmToFreq", "PM > Freq A"), control ("pmToPW", "PM > PW A") });

        performance = section ("Performance", 3, { knob ("wheelLfo", "Wheel > LFO"), knob ("wheelCutoff", "Wheel > Filter"), knob ("velAmp", "Vel > Amp"),
                                                   knob ("atVibrato", "AT > Vibrato"), knob ("atCutoff", "AT > Filter"), knob ("velCutoff", "Vel > Filter") });

        finishConstruction();
    }

    int AnalogPanel::getContentHeight() const
    {
        return headerHeight + gap + sectionHeight (3) + gap + sectionHeight (2);
    }

    void AnalogPanel::layoutContent (juce::Rectangle<int> area)
    {
        auto inner = area.reduced (cheek, 0);
        header = inner.removeFromTop (headerHeight);
        model->setBounds (header.withTrimmedLeft (header.getWidth() - 330).reduced (8, 6));

        inner.removeFromTop (gap);
        layoutRow (inner.removeFromTop (sectionHeight (3)), { controllers, oscillators, mixer, modifiers, output });
        inner.removeFromTop (gap);
        layoutRow (inner.removeFromTop (sectionHeight (2)), { modulation, polyMod, performance });
    }

    void AnalogPanel::paintBackground (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();
        Art::wood (g, bounds, juce::Colour (0xff5b3420), 3, true);

        const auto face = bounds.reduced ((float) (margin + cheek - 6), 4.0f);
        Art::brushedMetal (g, face, lnf.getTheme().face);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawRect (face, 1.2f);

        for (auto p : { face.getTopLeft().translated (8.0f, 8.0f), face.getTopRight().translated (-8.0f, 8.0f),
                        face.getBottomLeft().translated (8.0f, -8.0f), face.getBottomRight().translated (-8.0f, -8.0f) })
            Art::screw (g, p, 4.0f);

        if (! header.isEmpty())
        {
            const auto strip = juce::Rectangle<float> (face.getX() + 18.0f, (float) header.getY(), face.getWidth() - 36.0f, (float) header.getHeight());
            g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff2a2a2c), strip.getY(), juce::Colour (0xff0c0c0d), strip.getBottom()));
            g.fillRoundedRectangle (strip, 4.0f);

            g.setColour (juce::Colour (0xffe4e4e4));
            g.setFont (Fonts::display (25.0f, true));
            g.drawText ("Analog", strip.withTrimmedLeft (14.0f), juce::Justification::centredLeft);
            g.setColour (juce::Colour (0xff9a9a9a));
            g.setFont (Fonts::engraved (11.0f));
            g.drawText ("THREE-OSCILLATOR SYNTHESIZER  .  MODEL", strip.withTrimmedLeft (110.0f).withTrimmedRight (340.0f),
                        juce::Justification::centredLeft);
        }
    }
}
