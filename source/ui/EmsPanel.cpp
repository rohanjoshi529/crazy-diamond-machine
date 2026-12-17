#include "EmsPanel.h"
#include "engines/EmsEngine.h"
#include "dsp/ems/EmsParams.h"

namespace CrazyDiamondMachine
{
    namespace
    {
        using TooltipFn = std::function<juce::String (const juce::String& paramID)>;

        const juce::Colour board { 0xfff7f5ee };
        const juce::Colour ink { 0xff161616 };

        void paintPin (juce::Graphics& g, juce::Rectangle<float> r, float v, bool hovering)
        {
            const auto c = r.getCentre();
            const float d = juce::jmin (r.getWidth(), r.getHeight());

            g.setColour (juce::Colour (0xff2b2b2b));
            g.fillEllipse (juce::Rectangle<float> (d * 0.26f, d * 0.26f).withCentre (c));

            const float a = std::abs (v);
            if (a > 1.0e-4f)
            {
                // White, red and green pins, as on the original patch board: full, medium and light amounts.
                const auto head = a >= 0.75f ? juce::Colour (0xfff4f4ef) : (a >= 0.4f ? juce::Colour (0xffd63a2f) : juce::Colour (0xff3f9a52));
                const auto pin = juce::Rectangle<float> (d * 0.64f, d * 0.64f).withCentre (c);
                g.setColour (juce::Colours::black.withAlpha (0.35f));
                g.fillEllipse (pin.translated (1.0f, 1.5f));
                g.setGradientFill (juce::ColourGradient (head.brighter (0.4f), pin.getX(), pin.getY(), head.darker (0.35f), pin.getRight(), pin.getBottom(), false));
                g.fillEllipse (pin);
                g.setColour (juce::Colours::black.withAlpha (0.7f));
                g.drawEllipse (pin, 0.9f);

                if (v < 0.0f) // inverted: a bar across the head
                    g.fillRect (juce::Rectangle<float> (pin.getWidth() * 0.55f, 2.0f).withCentre (c));
            }

            if (hovering)
            {
                g.setColour (Themes::ems().accent);
                g.drawEllipse (juce::Rectangle<float> (d * 0.8f, d * 0.8f).withCentre (c), 1.4f);
            }
        }

        void capAll (Section* section, juce::Colour colour)
        {
            for (auto* child : section->getChildren())
                if (auto* k = dynamic_cast<Knob*> (child))
                    k->setCapColour (colour);
        }
    }

    //==============================================================================
    JoystickPad::JoystickPad (juce::RangedAudioParameter& x, juce::RangedAudioParameter& y)
        : attachX (x, [this] (float v) { valueX = v; repaint(); }),
          attachY (y, [this] (float v) { valueY = v; repaint(); })
    {
        attachX.sendInitialUpdate();
        attachY.sendInitialUpdate();
        setTooltip ("Joystick: drag to move X and Y together. Patch Joy X and Joy Y in the matrix to choose what they control. "
                    "Double-click to re-centre.");
    }

    juce::Rectangle<float> JoystickPad::travel() const
    {
        return getLocalBounds().toFloat().reduced (22.0f);
    }

    void JoystickPad::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();
        const auto& t = Themes::ems();

        // Housing and its square gate.
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff3a3a3d), bounds.getY(), juce::Colour (0xff17171a), bounds.getBottom()));
        g.fillRoundedRectangle (bounds, 8.0f);
        const auto gate = travel().expanded (6.0f);
        g.setColour (juce::Colour (0xff0b0b0c));
        g.fillRoundedRectangle (gate, 5.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawHorizontalLine ((int) gate.getCentreY(), gate.getX(), gate.getRight());
        g.drawVerticalLine ((int) gate.getCentreX(), gate.getY(), gate.getBottom());
        for (auto p : { bounds.getTopLeft().translated (9.0f, 9.0f), bounds.getTopRight().translated (-9.0f, 9.0f),
                        bounds.getBottomLeft().translated (9.0f, -9.0f), bounds.getBottomRight().translated (-9.0f, -9.0f) })
            Art::screw (g, p, 3.5f);

        // Stick: shaft from the pivot to the knob, which tilts towards the position.
        const auto area = travel();
        const juce::Point<float> pivot = area.getCentre();
        const juce::Point<float> tip (juce::jmap (valueX, -1.0f, 1.0f, area.getX(), area.getRight()),
                                      juce::jmap (valueY, -1.0f, 1.0f, area.getBottom(), area.getY()));

        g.setColour (juce::Colour (0xff2a2a2c));
        g.fillEllipse (juce::Rectangle<float> (26.0f, 26.0f).withCentre (pivot));
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.drawLine (juce::Line<float> (pivot.translated (2.0f, 3.0f), tip.translated (2.0f, 3.0f)), 8.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8d8d8), pivot.x, pivot.y, juce::Colour (0xff6a6a6a), tip.x, tip.y, false));
        g.drawLine (juce::Line<float> (pivot, tip), 6.0f);

        const auto knob = juce::Rectangle<float> (26.0f, 26.0f).withCentre (tip);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (knob.translated (2.0f, 3.0f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a5a5e), knob.getX() + 6.0f, knob.getY() + 5.0f, juce::Colour (0xff050505),
                                                 knob.getRight(), knob.getBottom(), true));
        g.fillEllipse (knob);
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.fillEllipse (juce::Rectangle<float> (8.0f, 5.0f).withCentre (knob.getCentre().translated (-4.0f, -6.0f)));

        if (isMouseOverOrDragging())
        {
            g.setColour (t.accent);
            g.drawEllipse (knob.expanded (2.0f), 1.5f);
        }
    }

    void JoystickPad::setFromMouse (juce::Point<float> position)
    {
        const auto area = travel();
        attachX.setValueAsPartOfGesture (juce::jlimit (-1.0f, 1.0f, juce::jmap (position.x, area.getX(), area.getRight(), -1.0f, 1.0f)));
        attachY.setValueAsPartOfGesture (juce::jlimit (-1.0f, 1.0f, juce::jmap (position.y, area.getBottom(), area.getY(), -1.0f, 1.0f)));
    }

    void JoystickPad::mouseDown (const juce::MouseEvent& e)
    {
        attachX.beginGesture();
        attachY.beginGesture();
        setFromMouse (e.position);
    }

    void JoystickPad::mouseDrag (const juce::MouseEvent& e) { setFromMouse (e.position); }

    void JoystickPad::mouseUp (const juce::MouseEvent&)
    {
        attachX.endGesture();
        attachY.endGesture();
    }

    void JoystickPad::mouseDoubleClick (const juce::MouseEvent&)
    {
        attachX.setValueAsCompleteGesture (0.0f);
        attachY.setValueAsCompleteGesture (0.0f);
    }

    //==============================================================================
    /** The patch board: sources down the side, destinations along the top, one pin per hole. */
    class EmsPanel::PinMatrix final : public juce::Component
    {
    public:
        PinMatrix (juce::AudioProcessorValueTreeState& state, int layerIndex)
        {
            for (int s = 0; s < Ems::numSources; ++s)
                for (int d = 0; d < Ems::numDestinations; ++d)
                {
                    auto* param = state.getParameter (EmsEngine::pinParamId (layerIndex, s, d));
                    jassert (param != nullptr);
                    const juce::String route = juce::String (Ems::sourceNames[s]) + " > " + Ems::destNames[d];
                    auto pin = std::make_unique<AmountToggle> (*param, 0.8f, paintPin, [route] (float v)
                    {
                        const auto amount = std::abs (v) < 1.0e-4f ? juce::String ("no pin") : juce::String (v, 2);
                        return "Pin " + route + ": " + amount
                             + "\nClick to insert or remove the pin, drag up or down to set the amount (negative inverts).";
                    });
                    addAndMakeVisible (*pin);
                    pins.push_back (std::move (pin));
                }
        }

        void paint (juce::Graphics& g) override
        {
            const auto grid = gridBounds();
            const float cell = cellSize();

            g.setColour (board);
            g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.0f);
            g.setColour (ink);
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 4.0f, 1.0f);

            // Alternate row shading and grid rules.
            for (int s = 0; s < Ems::numSources; ++s)
                if (s % 2 == 1)
                {
                    g.setColour (juce::Colours::black.withAlpha (0.04f));
                    g.fillRect (juce::Rectangle<float> (4.0f, grid.getY() + cell * (float) s, (float) getWidth() - 8.0f, cell));
                }

            g.setColour (ink.withAlpha (0.25f));
            for (int i = 0; i <= Ems::numDestinations; ++i)
                g.drawVerticalLine ((int) (grid.getX() + cell * (float) i), grid.getY(), grid.getBottom());
            for (int i = 0; i <= Ems::numSources; ++i)
                g.drawHorizontalLine ((int) (grid.getY() + cell * (float) i), grid.getX(), grid.getRight());

            g.setColour (ink);
            g.setFont (Fonts::label (12.0f));
            for (int s = 0; s < Ems::numSources; ++s)
                g.drawText (Ems::sourceNames[s], juce::Rectangle<float> (6.0f, grid.getY() + cell * (float) s, grid.getX() - 10.0f, cell),
                            juce::Justification::centredRight);

            for (int d = 0; d < Ems::numDestinations; ++d)
            {
                juce::Graphics::ScopedSaveState save (g);
                const float x = grid.getX() + cell * ((float) d + 0.5f);
                g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, x, grid.getY() - 4.0f));
                g.drawText (Ems::destNames[d], juce::Rectangle<float> (x, grid.getY() - 4.0f - cell * 0.5f, (float) headerHeight - 8.0f, cell),
                            juce::Justification::centredLeft);
            }
        }

        void resized() override
        {
            const auto grid = gridBounds();
            const float cell = cellSize();
            for (int s = 0; s < Ems::numSources; ++s)
                for (int d = 0; d < Ems::numDestinations; ++d)
                    pins[(size_t) (s * Ems::numDestinations + d)]->setBounds (
                        juce::Rectangle<float> (grid.getX() + cell * (float) d, grid.getY() + cell * (float) s, cell, cell).toNearestInt());
        }

    private:
        static constexpr int labelWidth = 78, headerHeight = 70;

        float cellSize() const
        {
            return juce::jmax (8.0f, juce::jmin ((float) (getWidth() - labelWidth - 6) / (float) Ems::numDestinations,
                                                 (float) (getHeight() - headerHeight - 6) / (float) Ems::numSources));
        }

        juce::Rectangle<float> gridBounds() const
        {
            const float cell = cellSize();
            return { (float) labelWidth, (float) headerHeight, cell * (float) Ems::numDestinations, cell * (float) Ems::numSources };
        }

        std::vector<std::unique_ptr<AmountToggle>> pins;
    };

    //==============================================================================
    /** Sixteen sequencer steps: on pad, pitch and filter faders. */
    class EmsPanel::StepGrid final : public juce::Component
    {
    public:
        StepGrid (juce::AudioProcessorValueTreeState& state, int layerIndex, const TooltipFn& tooltip)
        {
            for (int i = 0; i < Ems::maxSteps; ++i)
            {
                const auto onId = EmsEngine::stepParamId (layerIndex, "On", i);
                auto pad = std::make_unique<ParamSwitch> (*state.getParameter (onId), juce::String(), tooltip (onId));
                pad->setStyle (SwitchStyle::Pad);
                pad->setTabColour (i % 4 == 0 ? juce::Colour (0xff4a4a4e) : juce::Colour (0xff2e2e31));
                addAndMakeVisible (*pad);
                pads.push_back (std::move (pad));

                for (int k = 0; k < 2; ++k)
                {
                    const auto id = EmsEngine::stepParamId (layerIndex, k == 0 ? "Pitch" : "Filter", i);
                    auto slider = std::make_unique<juce::Slider> (juce::Slider::LinearVertical, k == 0 ? juce::Slider::TextBoxBelow : juce::Slider::NoTextBox);
                    if (k == 0)
                        slider->setTextBoxStyle (juce::Slider::TextBoxBelow, true, 36, 14);
                    slider->setColour (juce::Slider::textBoxTextColourId, ink);
                    slider->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
                    slider->setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
                    slider->setTooltip (tooltip (id) + "\nDrag to set, double-click to reset.");
                    addAndMakeVisible (*slider);
                    attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, *slider));
                    (k == 0 ? pitch : filter).push_back (std::move (slider));
                }
            }
        }

        ~StepGrid() override
        {
            attachments.clear();
        }

        void paint (juce::Graphics& g) override
        {
            g.setColour (ink);
            g.setFont (Fonts::label (12.0f, true));
            g.drawText ("Step", 0, 0, labelWidth, numberHeight, juce::Justification::centredLeft);
            g.drawText ("On", 0, padTop(), labelWidth, padHeight, juce::Justification::centredLeft);
            g.drawText ("Pitch", 0, pitchTop(), labelWidth, 20, juce::Justification::centredLeft);
            g.drawText ("Filter", 0, filterTop(), labelWidth, 20, juce::Justification::centredLeft);

            g.setFont (Fonts::label (11.0f));
            const float w = columnWidth();
            for (int i = 0; i < Ems::maxSteps; ++i)
            {
                const auto column = juce::Rectangle<float> ((float) labelWidth + w * (float) i, 0.0f, w, (float) getHeight());
                if ((i / 4) % 2 == 1)
                {
                    g.setColour (juce::Colours::black.withAlpha (0.05f));
                    g.fillRect (column);
                }
                g.setColour (ink);
                g.drawText (juce::String (i + 1), column.withHeight ((float) numberHeight), juce::Justification::centred);
            }
        }

        void resized() override
        {
            const float w = columnWidth();
            const int filterHeight = getHeight() - filterTop();
            for (int i = 0; i < Ems::maxSteps; ++i)
            {
                const int x = labelWidth + (int) (w * (float) i);
                const int cw = (int) w;
                pads[(size_t) i]->setBounds (x + 2, padTop(), cw - 4, padHeight);
                pitch[(size_t) i]->setBounds (x, pitchTop(), cw, pitchHeight);
                filter[(size_t) i]->setBounds (x, filterTop(), cw, filterHeight);
            }
        }

    private:
        static constexpr int labelWidth = 52, numberHeight = 16, padHeight = 22, pitchHeight = 96;
        int padTop() const { return numberHeight + 2; }
        int pitchTop() const { return padTop() + padHeight + 4; }
        int filterTop() const { return pitchTop() + pitchHeight + 4; }
        float columnWidth() const { return (float) (getWidth() - labelWidth) / (float) Ems::maxSteps; }

        std::vector<std::unique_ptr<ParamSwitch>> pads;
        std::vector<std::unique_ptr<juce::Slider>> pitch, filter;
        std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    };

    //==============================================================================
    EmsPanel::EmsPanel (juce::AudioProcessorValueTreeState& s, int layerIndex)
        : EnginePanel (s, EmsEngine::paramIdPrefix (layerIndex), "ems", Themes::ems())
    {
        const TooltipFn tooltip = [this] (const juce::String& id) { return tooltipFor (id.substring (prefix.length())); };

        // Patch matrix
        auto* matrix = own (std::make_unique<PinMatrix> (state, layerIndex));
        for (int src = 0; src < Ems::numSources; ++src)
            for (int dst = 0; dst < Ems::numDestinations; ++dst)
                markUsed (EmsEngine::pinParamId (layerIndex, src, dst).substring (prefix.length()));
        matrixSection = section ("Patch Matrix", 1, { matrix });
        matrixSection->customLayout = [matrix] (juce::Rectangle<int> area) { matrix->setBounds (area); };

        oscSection = section ("Oscillators", 5, {
            knob ("osc1Tune", "Osc 1 Tune"), knob ("osc1Fine", "Osc 1 Fine"), knob ("osc1Sine", "Osc 1 Sine"), knob ("osc1Saw", "Osc 1 Saw"), knob ("noiseColour", "Noise Colour"),
            knob ("osc2Tune", "Osc 2 Tune"), knob ("osc2Fine", "Osc 2 Fine"), knob ("osc2Square", "Osc 2 Square"), knob ("osc2Tri", "Osc 2 Triangle"), knob ("osc2Shape", "Osc 2 Shape"),
            control ("osc3KeyTrack", "Osc 3 Keys"), knob ("osc3Tune", "Osc 3 Tune"), knob ("osc3Rate", "Osc 3 Rate"), knob ("osc3Square", "Osc 3 Square"), knob ("osc3Tri", "Osc 3 Triangle") });

        filterSection = section ("Filter & Output", 5, { knob ("cutoff", "Frequency"), knob ("resonance", "Response"), knob ("filterKeyTrack", "Key Track"),
                                                         knob ("drift", "Drift"), knob ("level", "Level") });

        // Joystick with its MIDI controller assignments.
        markUsed ("joyX");
        markUsed ("joyY");
        auto* joystick = own (std::make_unique<JoystickPad> (parameter ("joyX"), parameter ("joyY")));
        auto* joyXcc = knob ("joyXcc", "X Ctrl #");
        auto* joyYcc = knob ("joyYcc", "Y Ctrl #");
        joySection = section ("Joystick", 2, { joystick, joyXcc, joyYcc });
        joySection->customLayout = [joystick, joyXcc, joyYcc] (juce::Rectangle<int> area)
        {
            auto knobs = area.removeFromBottom (cellH);
            const int side = juce::jmin (area.getWidth(), area.getHeight() - 4);
            joystick->setBounds (area.withSizeKeepingCentre (side, side));
            joyXcc->setBounds (knobs.removeFromLeft (knobs.getWidth() / 2));
            joyYcc->setBounds (knobs);
        };

        envSection = section ("Trapezoid Envelope", 6, { knob ("envAttack", "Attack"), knob ("envOn", "On Time"), knob ("envDecay", "Decay"),
                                                         knob ("envOff", "Off Time"), control ("envRepeat", "Repeat"), knob ("envVca", "Env > VCA") });

        reverbSection = section ("Spring Reverb", 3, { knob ("reverbMix", "Mix"), knob ("reverbDecay", "Decay"), knob ("reverbTone", "Tone") });

        seqSection = section ("Sequencer", 7, { control ("seqOn", "Run"), knob ("seqRun", "Runs"), knob ("seqSteps", "Steps"), knob ("seqRate", "Rate"),
                                                knob ("seqGate", "Gate"), control ("seqTranspose", "Key Transp."), knob ("seqFilterAmt", "> Filter") });

        auto* steps = own (std::make_unique<StepGrid> (state, layerIndex, tooltip));
        for (int i = 0; i < Ems::maxSteps; ++i)
            for (auto* kind : { "On", "Pitch", "Filter" })
                markUsed (EmsEngine::stepParamId (layerIndex, kind, i).substring (prefix.length()));
        stepsSection = section ("Sequencer Steps", 1, { steps });
        stepsSection->customLayout = [steps] (juce::Rectangle<int> area) { steps->setBounds (area); };

        // Coloured caps by function.
        capAll (oscSection, juce::Colour (0xffc0392b));
        capAll (filterSection, juce::Colour (0xff2471a3));
        capAll (joySection, juce::Colour (0xff555555));
        capAll (envSection, juce::Colour (0xffe1b12c));
        capAll (reverbSection, juce::Colour (0xff2e8b57));
        capAll (seqSection, juce::Colour (0xffd8d8d8));

        finishConstruction();
    }

    int EmsPanel::getContentHeight() const
    {
        return headerHeight + gap + (sectionHeight (3) + gap + sectionHeight (1)) + gap + sectionHeight (1) + gap + stepsHeight;
    }

    void EmsPanel::layoutContent (juce::Rectangle<int> area)
    {
        auto inner = area.reduced (8, 0);
        header = inner.removeFromTop (headerHeight);
        inner.removeFromTop (gap);

        auto top = inner.removeFromTop (sectionHeight (3) + gap + sectionHeight (1));
        matrixSection->setBounds (top.removeFromLeft (matrixWidth));
        top.removeFromLeft (gap);
        joySection->setBounds (top.removeFromRight (joystickWidth));
        top.removeFromRight (gap);
        oscSection->setBounds (top.removeFromTop (sectionHeight (3)));
        top.removeFromTop (gap);
        filterSection->setBounds (top);

        inner.removeFromTop (gap);
        layoutRow (inner.removeFromTop (sectionHeight (1)), { envSection, reverbSection, seqSection });
        inner.removeFromTop (gap);
        stepsSection->setBounds (inner.removeFromTop (stepsHeight));
    }

    void EmsPanel::paintBackground (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();
        Art::wood (g, bounds, juce::Colour (0xff8a5a32), 17, true); // teak case sides

        const auto face = bounds.reduced ((float) margin + 2.0f, 3.0f);
        g.setColour (lnf.getTheme().face);
        g.fillRect (face);
        g.setColour (ink);
        g.drawRect (face, 1.5f);

        if (! header.isEmpty())
        {
            const auto strip = header.toFloat();
            g.setColour (ink);
            g.fillRect (strip);
            g.setColour (lnf.getTheme().face);
            g.setFont (Fonts::label (17.0f, true));
            g.drawText ("E M S", strip.withTrimmedLeft (12.0f), juce::Justification::centredLeft);
            g.setFont (Fonts::label (12.0f));
            g.drawText ("VOLTAGE-CONTROLLED STUDIO  .  PATCH WITH PINS, PLAY WITH THE JOYSTICK", strip.withTrimmedLeft (80.0f),
                        juce::Justification::centredLeft);
        }
    }
}
