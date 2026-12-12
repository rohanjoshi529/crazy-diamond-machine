#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "EngineParamsPanel.h"
#include <array>
#include <memory>
#include <vector>

namespace CrazyDiamondMachine
{
    /** XY joystick pad bound to two parameters (automatable, gestures reported to the host). */
    class JoystickPad final : public juce::Component
    {
    public:
        JoystickPad (juce::RangedAudioParameter& x, juce::RangedAudioParameter& y);

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;

    private:
        void setFromMouse (juce::Point<float> position);

        float valueX = 0.0f, valueY = 0.0f;
        juce::ParameterAttachment attachX, attachY;
    };

    /** The whole EMS page for one layer: joystick, pin matrix, sequencer and knobs. */
    class EmsPanel final : public juce::Component
    {
    public:
        EmsPanel (juce::AudioProcessorValueTreeState& state, int layerIndex);
        ~EmsPanel() override;

        int getHeightForWidth (int width) const;
        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
        using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

        static constexpr int topHeight = 410;
        static constexpr int seqHeight = 240;
        static constexpr int matrixLabelWidth = 84;
        static constexpr int matrixHeaderHeight = 54;
        static constexpr int matrixCell = 40;

        std::unique_ptr<JoystickPad> joystick;
        juce::Slider joyXcc, joyYcc;
        juce::Label joyXccLabel, joyYccLabel;
        std::unique_ptr<SliderAttachment> joyXccAttachment, joyYccAttachment;

        std::vector<std::unique_ptr<juce::Slider>> pinSliders; // [source * numDestinations + destination]
        std::vector<std::unique_ptr<SliderAttachment>> pinAttachments;

        std::vector<std::unique_ptr<juce::ToggleButton>> stepOnButtons;
        std::vector<std::unique_ptr<juce::Slider>> stepPitchSliders, stepFilterSliders;
        std::vector<std::unique_ptr<ButtonAttachment>> stepOnAttachments;
        std::vector<std::unique_ptr<SliderAttachment>> stepSliderAttachments;

        std::unique_ptr<EngineParamsPanel> knobs;

        juce::Rectangle<int> joystickArea, matrixArea, seqArea;
    };
}
