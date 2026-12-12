#include "EmsPanel.h"
#include "engines/EmsEngine.h"
#include "dsp/ems/EmsParams.h"

namespace CrazyDiamondMachine
{
    namespace
    {
        const juce::Colour accent { 0xff7fd1ff };
        const juce::Colour padColour { 0xff101117 };
        const juce::Colour gridColour { 0xff2c2e3a };

        const char* const destShortNames[Ems::numDestinations] = { "Filt In", "Out", "O1 Pitch", "O2 Pitch", "O3 Pitch", "Cutoff", "Res", "Level", "Reverb" };

        juce::RangedAudioParameter& getParam (juce::AudioProcessorValueTreeState& state, const juce::String& id)
        {
            auto* p = state.getParameter (id);
            jassert (p != nullptr);
            return *p;
        }
    }

    //==============================================================================
    JoystickPad::JoystickPad (juce::RangedAudioParameter& x, juce::RangedAudioParameter& y)
        : attachX (x, [this] (float v) { valueX = v; repaint(); }),
          attachY (y, [this] (float v) { valueY = v; repaint(); })
    {
        attachX.sendInitialUpdate();
        attachY.sendInitialUpdate();
    }

    void JoystickPad::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();
        g.setColour (padColour);
        g.fillRoundedRectangle (bounds, 8.0f);

        g.setColour (gridColour);
        g.drawHorizontalLine (getHeight() / 2, 0.0f, bounds.getWidth());
        g.drawVerticalLine (getWidth() / 2, 0.0f, bounds.getHeight());
        g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.0f);

        const float px = juce::jmap (valueX, -1.0f, 1.0f, 8.0f, bounds.getWidth() - 8.0f);
        const float py = juce::jmap (valueY, -1.0f, 1.0f, bounds.getHeight() - 8.0f, 8.0f);
        g.setColour (accent.withAlpha (0.25f));
        g.fillEllipse (px - 14.0f, py - 14.0f, 28.0f, 28.0f);
        g.setColour (accent);
        g.fillEllipse (px - 6.0f, py - 6.0f, 12.0f, 12.0f);
    }

    void JoystickPad::setFromMouse (juce::Point<float> position)
    {
        const float x = juce::jlimit (-1.0f, 1.0f, juce::jmap (position.x, 8.0f, (float) getWidth() - 8.0f, -1.0f, 1.0f));
        const float y = juce::jlimit (-1.0f, 1.0f, juce::jmap (position.y, (float) getHeight() - 8.0f, 8.0f, -1.0f, 1.0f));
        attachX.setValueAsPartOfGesture (x);
        attachY.setValueAsPartOfGesture (y);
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
        attachX.setValueAsCompleteGesture (0.0f); // re-centre
        attachY.setValueAsCompleteGesture (0.0f);
    }

    //==============================================================================
    EmsPanel::EmsPanel (juce::AudioProcessorValueTreeState& state, int layerIndex)
    {
        const auto prefix = EmsEngine::paramIdPrefix (layerIndex);

        // Joystick and its MIDI CC assignments
        joystick = std::make_unique<JoystickPad> (getParam (state, prefix + "joyX"), getParam (state, prefix + "joyY"));
        addAndMakeVisible (*joystick);

        for (auto* s : { &joyXcc, &joyYcc })
        {
            s->setSliderStyle (juce::Slider::IncDecButtons);
            s->setTextBoxStyle (juce::Slider::TextBoxLeft, false, 40, 22);
            addAndMakeVisible (*s);
        }
        joyXccLabel.setText ("X CC", juce::dontSendNotification);
        joyYccLabel.setText ("Y CC", juce::dontSendNotification);
        addAndMakeVisible (joyXccLabel);
        addAndMakeVisible (joyYccLabel);
        joyXccAttachment = std::make_unique<SliderAttachment> (state, prefix + "joyXcc", joyXcc);
        joyYccAttachment = std::make_unique<SliderAttachment> (state, prefix + "joyYcc", joyYcc);

        // Pin matrix
        for (int s = 0; s < Ems::numSources; ++s)
            for (int d = 0; d < Ems::numDestinations; ++d)
            {
                auto slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
                slider->setColour (juce::Slider::rotarySliderFillColourId, accent);
                slider->setPopupDisplayEnabled (true, true, this);
                slider->setDoubleClickReturnValue (true, 0.0);
                addAndMakeVisible (*slider);
                pinAttachments.push_back (std::make_unique<SliderAttachment> (state, EmsEngine::pinParamId (layerIndex, s, d), *slider));
                pinSliders.push_back (std::move (slider));
            }

        // Sequencer steps
        for (int i = 0; i < Ems::maxSteps; ++i)
        {
            auto on = std::make_unique<juce::ToggleButton>();
            addAndMakeVisible (*on);
            stepOnAttachments.push_back (std::make_unique<ButtonAttachment> (state, EmsEngine::stepParamId (layerIndex, "On", i), *on));
            stepOnButtons.push_back (std::move (on));

            for (int k = 0; k < 2; ++k)
            {
                auto slider = std::make_unique<juce::Slider> (juce::Slider::LinearBarVertical, juce::Slider::TextBoxBelow);
                slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 44, 16);
                slider->setColour (juce::Slider::trackColourId, accent.withAlpha (0.6f));
                addAndMakeVisible (*slider);
                stepSliderAttachments.push_back (std::make_unique<SliderAttachment> (
                    state, EmsEngine::stepParamId (layerIndex, k == 0 ? "Pitch" : "Filter", i), *slider));
                (k == 0 ? stepPitchSliders : stepFilterSliders).push_back (std::move (slider));
            }
        }

        // Everything else as knobs
        knobs = std::make_unique<EngineParamsPanel> (state, prefix, "Layer " + juce::String (layerIndex + 1) + " EMS ",
                                                     juce::StringArray { "_pin_", "_step", "_joyX", "_joyY" });
        addAndMakeVisible (*knobs);
    }

    EmsPanel::~EmsPanel() = default;

    int EmsPanel::getHeightForWidth (int width) const
    {
        return topHeight + seqHeight + knobs->getHeightForWidth (width) + 24;
    }

    void EmsPanel::paint (juce::Graphics& g)
    {
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText ("JOYSTICK", joystickArea.withHeight (20), juce::Justification::centredLeft);
        g.drawText ("PIN MATRIX  (source > destination)", matrixArea.withHeight (20), juce::Justification::centredLeft);
        g.drawText ("SEQUENCER", seqArea.withHeight (20), juce::Justification::centredLeft);

        // Matrix labels
        g.setFont (juce::FontOptions (11.0f));
        const int gridX = matrixArea.getX() + matrixLabelWidth;
        const int gridY = matrixArea.getY() + matrixHeaderHeight;

        for (int d = 0; d < Ems::numDestinations; ++d)
            g.drawFittedText (destShortNames[d], gridX + d * matrixCell, matrixArea.getY() + 22, matrixCell, matrixHeaderHeight - 24,
                              juce::Justification::centredBottom, 2);

        for (int s = 0; s < Ems::numSources; ++s)
            g.drawText (Ems::sourceNames[s], matrixArea.getX(), gridY + s * matrixCell, matrixLabelWidth - 6, matrixCell,
                        juce::Justification::centredRight);

        // Sequencer labels
        const int labelX = seqArea.getX();
        const int stepsY = seqArea.getY() + 22;
        g.drawText ("On", labelX, stepsY + 18, 50, 24, juce::Justification::centredLeft);
        g.drawText ("Pitch", labelX, stepsY + 46, 50, 24, juce::Justification::centredLeft);
        g.drawText ("Filter", labelX, stepsY + 136, 50, 24, juce::Justification::centredLeft);

        const int colWidth = juce::jmax (30, (seqArea.getWidth() - 56) / Ems::maxSteps);
        for (int i = 0; i < Ems::maxSteps; ++i)
            g.drawText (juce::String (i + 1), labelX + 56 + i * colWidth, stepsY, colWidth, 16, juce::Justification::centred);
    }

    void EmsPanel::resized()
    {
        auto area = getLocalBounds().reduced (8);

        auto top = area.removeFromTop (topHeight);
        joystickArea = top.removeFromLeft (260);
        top.removeFromLeft (24);
        matrixArea = top;

        // Joystick + CC selectors
        auto joy = joystickArea.withTrimmedTop (24);
        joystick->setBounds (joy.removeFromTop (240).withWidth (240));
        joy.removeFromTop (12);
        auto ccRow = joy.removeFromTop (26);
        joyXccLabel.setBounds (ccRow.removeFromLeft (40));
        joyXcc.setBounds (ccRow.removeFromLeft (90));
        ccRow.removeFromLeft (10);
        joyYccLabel.setBounds (ccRow.removeFromLeft (40));
        joyYcc.setBounds (ccRow.removeFromLeft (90));

        // Pin matrix grid
        const int gridX = matrixArea.getX() + matrixLabelWidth;
        const int gridY = matrixArea.getY() + matrixHeaderHeight;
        for (int s = 0; s < Ems::numSources; ++s)
            for (int d = 0; d < Ems::numDestinations; ++d)
                pinSliders[(size_t) (s * Ems::numDestinations + d)]->setBounds (gridX + d * matrixCell + 2, gridY + s * matrixCell + 2,
                                                                                 matrixCell - 4, matrixCell - 4);

        // Sequencer grid
        seqArea = area.removeFromTop (seqHeight);
        const int stepsY = seqArea.getY() + 22;
        const int colWidth = juce::jmax (30, (seqArea.getWidth() - 56) / Ems::maxSteps);
        for (int i = 0; i < Ems::maxSteps; ++i)
        {
            const int x = seqArea.getX() + 56 + i * colWidth;
            stepOnButtons[(size_t) i]->setBounds (x + colWidth / 2 - 12, stepsY + 18, 24, 24);
            stepPitchSliders[(size_t) i]->setBounds (x + 2, stepsY + 46, colWidth - 4, 86);
            stepFilterSliders[(size_t) i]->setBounds (x + 2, stepsY + 136, colWidth - 4, 80);
        }

        // Knobs
        area.removeFromTop (8);
        knobs->setBounds (area.getX(), area.getY(), area.getWidth(), knobs->getHeightForWidth (area.getWidth()));
    }
}
