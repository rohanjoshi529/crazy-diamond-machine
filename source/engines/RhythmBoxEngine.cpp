#include "RhythmBoxEngine.h"

namespace CrazyDiamondMachine
{
    namespace
    {
        using namespace Rhythm;

        enum class Kind { Float, Bool, Choice, Int };

        struct Spec
        {
            juce::String key;  // STABLE: forms the parameter ID
            juce::String name;
            Kind kind;
            float min, max;
            float centre;      // skew centre for Float (0 = linear)
            const char* choices;
        };

        /** The single list of Rhythm Box parameters (defaults come from Params). APPEND only. */
        template <typename Fn>
        void forEachParam (Params& p, Fn&& fn)
        {
            const auto F = Kind::Float, B = Kind::Bool, C = Kind::Choice, I = Kind::Int;

            for (int v = 0; v < numVoices; ++v)
            {
                const juce::String key (voiceKeys[(size_t) v]), name (voiceNames[(size_t) v]);
                fn (Spec { key + "_level", name + " Level", F, 0, 1, 0, nullptr }, p.voiceLevel[(size_t) v]);
                fn (Spec { key + "_tune", name + " Tune", F, -1, 1, 0, nullptr }, p.voiceTune[(size_t) v]);
                fn (Spec { key + "_decay", name + " Decay", F, -1, 1, 0, nullptr }, p.voiceDecay[(size_t) v]);
            }

            fn (Spec { "playMode", "Pattern Play", C, 0, 2, 0, playModeNames }, p.playMode);
            fn (Spec { "pattern", "Pattern", C, 0, 4, 0, patternNames }, p.pattern);
            fn (Spec { "tempo", "Free Tempo", F, 40, 240, 0, nullptr }, p.tempo);
            fn (Spec { "swing", "Swing", F, 0, 0.75f, 0, nullptr }, p.swing);
            fn (Spec { "length", "Pattern Length", I, 1, 16, 0, nullptr }, p.length);

            fn (Spec { "gatedSend", "Gated Reverb Send", F, 0, 1, 0, nullptr }, p.gatedSend);
            fn (Spec { "gatedSize", "Gated Size", F, 0, 1, 0, nullptr }, p.gatedSize);
            fn (Spec { "gatedHold", "Gated Hold", F, 0.02f, 1, 0.25f, nullptr }, p.gatedHold);
            fn (Spec { "gatedRelease", "Gated Release", F, 0.005f, 0.5f, 0.06f, nullptr }, p.gatedRelease);
            fn (Spec { "echoSend", "Echo Send", F, 0, 1, 0, nullptr }, p.echoSend);
            fn (Spec { "echoSync", "Echo Time", C, 0, 3, 0, echoSyncNames }, p.echoSync);
            fn (Spec { "echoFeedback", "Echo Feedback", F, 0, 0.9f, 0, nullptr }, p.echoFeedback);
            fn (Spec { "level", "Level", F, 0, 1, 0, nullptr }, p.level);

            for (int v = 0; v < numVoices; ++v)
                for (int s = 0; s < numSteps; ++s)
                    fn (Spec { "u_" + juce::String (voiceKeys[(size_t) v]) + "_" + juce::String (s + 1),
                               "User " + juce::String (voiceNames[(size_t) v]) + " Step " + juce::String (s + 1),
                               B, 0, 1, 0, nullptr },
                        p.user[(size_t) v][(size_t) s]);
        }

        /** Reads the current values of a layer's Rhythm parameters (message thread). */
        Params readParams (juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix)
        {
            Params p;
            forEachParam (p, [&] (const Spec& s, float& field)
            {
                if (auto* value = apvts.getRawParameterValue (prefix + s.key))
                    field = value->load();
            });
            return p;
        }

        /** Writes every value that differs from the current state, as host-visible gestures. */
        void writeParams (juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, Params p)
        {
            forEachParam (p, [&] (const Spec& s, float& field)
            {
                auto* param = apvts.getParameter (prefix + s.key);
                auto* current = apvts.getRawParameterValue (prefix + s.key);
                if (param != nullptr && current != nullptr && current->load() != field)
                {
                    param->beginChangeGesture();
                    param->setValueNotifyingHost (param->convertTo0to1 (field));
                    param->endChangeGesture();
                }
            });
        }
    }

    juce::String RhythmBoxEngine::paramIdPrefix (int layerIndex)
    {
        return "layer" + juce::String (layerIndex + 1) + "_rb_";
    }

    juce::String RhythmBoxEngine::userStepId (int layerIndex, int voice, int step)
    {
        return paramIdPrefix (layerIndex) + "u_" + juce::String (voiceKeys[(size_t) voice]) + "_" + juce::String (step + 1);
    }

    void RhythmBoxEngine::addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex)
    {
        using namespace juce;
        constexpr int version = 1;
        const String idPrefix = paramIdPrefix (layerIndex);
        const String namePrefix = "Layer " + String (layerIndex + 1) + " Rhythm ";

        Params defaults;
        forEachParam (defaults, [&] (const Spec& s, float& field)
        {
            const ParameterID id { idPrefix + s.key, version };
            const String name = namePrefix + s.name;

            switch (s.kind)
            {
                case Kind::Choice:
                    layout.add (std::make_unique<AudioParameterChoice> (id, name, StringArray::fromTokens (s.choices, "|", ""), (int) field));
                    break;
                case Kind::Bool:
                    layout.add (std::make_unique<AudioParameterBool> (id, name, field >= 0.5f));
                    break;
                case Kind::Int:
                    layout.add (std::make_unique<AudioParameterInt> (id, name, (int) s.min, (int) s.max, (int) field));
                    break;
                case Kind::Float:
                default:
                {
                    NormalisableRange<float> range (s.min, s.max);
                    if (s.centre > s.min && s.centre < s.max && s.centre != 0.0f)
                        range.setSkewForCentre (s.centre);
                    layout.add (std::make_unique<AudioParameterFloat> (id, name, range, field));
                    break;
                }
            }
        });
    }

    void RhythmBoxEngine::applyMamaSetup (juce::AudioProcessorValueTreeState& apvts, int layerIndex)
    {
        const auto prefix = paramIdPrefix (layerIndex);
        auto p = readParams (apvts, prefix);
        Rhythm::applyMamaSetup (p);
        writeParams (apvts, prefix, p);
    }

    void RhythmBoxEngine::copyPatternToUser (juce::AudioProcessorValueTreeState& apvts, int layerIndex)
    {
        const auto prefix = paramIdPrefix (layerIndex);
        auto p = readParams (apvts, prefix);
        const int pattern = juce::jlimit (0, 4, (int) std::lround (p.pattern));
        if (pattern == UserPattern)
            return;

        for (int v = 0; v < numVoices; ++v)
            for (int s = 0; s < numSteps; ++s)
                p.user[(size_t) v][(size_t) s] = presetStepVelocity (pattern, v, s) > 0.0f ? 1.0f : 0.0f;
        p.pattern = (float) UserPattern;
        writeParams (apvts, prefix, p);
    }

    std::vector<std::pair<juce::String, float>> RhythmBoxEngine::getValues (int layerIndex, Rhythm::Params values)
    {
        const auto prefix = paramIdPrefix (layerIndex);
        std::vector<std::pair<juce::String, float>> result;
        forEachParam (values, [&] (const Spec& s, float& field) { result.emplace_back (prefix + s.key, field); });
        return result;
    }

    void RhythmBoxEngine::attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex)
    {
        const auto prefix = paramIdPrefix (layerIndex);
        bindings.clear();

        forEachParam (params, [&] (const Spec& s, float& field)
        {
            auto* value = apvts.getRawParameterValue (prefix + s.key);
            jassert (value != nullptr);
            if (value != nullptr)
                bindings.emplace_back (value, &field);
        });
    }

    void RhythmBoxEngine::prepare (double sampleRate, int maximumBlockSize)
    {
        synth.prepare (sampleRate, maximumBlockSize);
    }

    void RhythmBoxEngine::reset()
    {
        synth.reset();
    }

    void RhythmBoxEngine::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
        for (const auto& [value, field] : bindings) // atomic loads only
            *field = value->load();

        synth.setParams (params);
        synth.render (buffer, midi, numSamples);
    }
}
