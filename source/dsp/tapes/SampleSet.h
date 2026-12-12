#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>

namespace CrazyDiamondMachine::Tapes
{
    /**
        A loaded folder of per-key tape samples. Built on the loader thread, then published
        to the audio thread read-only; it is never modified after publishing.
    */
    struct SampleSet
    {
        struct Sample
        {
            juce::AudioBuffer<float> audio; // mono, already summed
            double sampleRate = 44100.0;
            int rootNote = 60;
        };

        std::vector<Sample> samples;
        std::array<int, 128> nearest {}; // for every MIDI note: index of the closest sample (-1 if none)
        juce::String folder;

        /** Fills `nearest` (ties go to the lower sample). Call after filling samples. */
        void buildKeyMap()
        {
            for (int note = 0; note < 128; ++note)
            {
                int best = -1, bestDistance = 1000;
                for (int i = 0; i < (int) samples.size(); ++i)
                {
                    const int distance = std::abs (samples[(size_t) i].rootNote - note);
                    if (distance < bestDistance
                        || (distance == bestDistance && best >= 0 && samples[(size_t) i].rootNote < samples[(size_t) best].rootNote))
                    {
                        best = i;
                        bestDistance = distance;
                    }
                }
                nearest[(size_t) note] = best;
            }
        }
    };
}
