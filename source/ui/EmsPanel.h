#pragma once

#include "EnginePanel.h"

namespace CrazyDiamondMachine
{
    /** XY joystick bound to two parameters (automatable, gestures reported to the host). */
    class JoystickPad final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        JoystickPad (juce::RangedAudioParameter& x, juce::RangedAudioParameter& y);

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;

    private:
        juce::Rectangle<float> travel() const;
        void setFromMouse (juce::Point<float>);

        float valueX = 0.0f, valueY = 0.0f;
        juce::ParameterAttachment attachX, attachY;
    };

    /** EMS page: VCS3-style panel with the pin matrix as a clickable grid, joystick, knobs and sequencer. */
    class EmsPanel final : public EnginePanel
    {
    public:
        EmsPanel (juce::AudioProcessorValueTreeState&, int layerIndex);

    protected:
        int getContentHeight() const override;
        void layoutContent (juce::Rectangle<int>) override;
        void paintBackground (juce::Graphics&) override;

    private:
        class PinMatrix;
        class StepGrid;

        Section *matrixSection = nullptr, *oscSection = nullptr, *filterSection = nullptr, *joySection = nullptr;
        Section *envSection = nullptr, *reverbSection = nullptr, *seqSection = nullptr, *stepsSection = nullptr;
        juce::Rectangle<int> header;

        static constexpr int headerHeight = 30, matrixWidth = 372, joystickWidth = 240, stepsHeight = 236;
    };
}
