#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace CrazyDiamondMachine
{
    namespace ParamIDs
    {
        /** Stable ID. NEVER rename. */
        inline const juce::String masterVolume { "master_volume" };
    }

    /** Number of layer slots. */
    inline constexpr int layerCount = 2;

    /**
        Every parameter of the plugin: master volume, each layer (and its engines) and the
        global effects. Kept apart from the processor so the unit tests can build it too.
    */
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
}
