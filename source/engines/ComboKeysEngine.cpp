#include "ComboKeysEngine.h"

namespace CrazyDiamondMachine
{
    namespace
    {
        using namespace Combo;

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

        /** The single list of Combo Keys parameters (defaults come from Params). APPEND only. */
        template <typename Fn>
        void forEachParam (Params& p, Fn&& fn)
        {
            const auto F = Kind::Float, B = Kind::Bool, C = Kind::Choice, I = Kind::Int;

            fn (Spec { "model", "Model", C, 0, 2, 0, modelNames }, p.model);
            fn (Spec { "level", "Level", F, 0, 1, 0, nullptr }, p.level);

            fn (Spec { "lwFlute", "Lowrey Flute", F, 0, 1, 0, nullptr }, p.lwFlute);
            fn (Spec { "lwHarpsichord", "Lowrey Harpsichord", F, 0, 1, 0, nullptr }, p.lwHarpsichord);
            fn (Spec { "lwVibraharp", "Lowrey Vibraharp", F, 0, 1, 0, nullptr }, p.lwVibraharp);
            fn (Spec { "lwGuitar", "Lowrey Guitar", F, 0, 1, 0, nullptr }, p.lwGuitar);
            fn (Spec { "lwMusicBox", "Lowrey Music Box", F, 0, 1, 0, nullptr }, p.lwMusicBox);
            fn (Spec { "lwVibratoDepth", "Lowrey Vibrato Depth", F, 0, 1, 0, nullptr }, p.lwVibratoDepth);
            fn (Spec { "lwVibratoRate", "Lowrey Vibrato Rate", F, 3, 9, 0, nullptr }, p.lwVibratoRate);
            fn (Spec { "lwSustain", "Lowrey Sustain", F, 0.03f, 4, 0.6f, nullptr }, p.lwSustain);
            fn (Spec { "lwBrilliance", "Lowrey Brilliance", F, -1, 1, 0, nullptr }, p.lwBrilliance);

            fn (Spec { "solViolin", "Solina Violin", F, 0, 1, 0, nullptr }, p.solViolin);
            fn (Spec { "solViola", "Solina Viola", F, 0, 1, 0, nullptr }, p.solViola);
            fn (Spec { "solCello", "Solina Cello", F, 0, 1, 0, nullptr }, p.solCello);
            fn (Spec { "solBass", "Solina Bass", F, 0, 1, 0, nullptr }, p.solBass);
            fn (Spec { "solCrescendo", "Solina Crescendo", F, 0.005f, 4, 0.5f, nullptr }, p.solCrescendo);
            fn (Spec { "solSustain", "Solina Sustain", F, 0.03f, 5, 1.0f, nullptr }, p.solSustain);
            fn (Spec { "solEnsemble", "Solina Ensemble", F, 0, 1, 0, nullptr }, p.solEnsemble);
            fn (Spec { "solTone", "Solina Tone", F, -1, 1, 0, nullptr }, p.solTone);

            static const char* drawbarNames[numDrawbars] = { "16'", "5 1/3'", "8'", "4'", "2 2/3'", "2'", "1 3/5'", "1 1/3'", "1'" };
            for (int i = 0; i < numDrawbars; ++i)
                fn (Spec { "drawbar" + juce::String (i + 1), juce::String ("Combo Drawbar ") + drawbarNames[i], I, 0, 8, 0, nullptr },
                    p.drawbars[(size_t) i]);

            fn (Spec { "percOn", "Combo Percussion", B, 0, 1, 0, nullptr }, p.percOn);
            fn (Spec { "percHarmonic", "Combo Perc Harmonic", C, 0, 1, 0, "Second|Third" }, p.percHarmonic);
            fn (Spec { "percDecay", "Combo Perc Decay", C, 0, 1, 0, "Fast|Slow" }, p.percDecay);
            fn (Spec { "percSoft", "Combo Perc Soft", B, 0, 1, 0, nullptr }, p.percSoft);
            fn (Spec { "keyClick", "Combo Key Click", F, 0, 1, 0, nullptr }, p.keyClick);
            fn (Spec { "cmVibrato", "Combo Vibrato", F, 0, 1, 0, nullptr }, p.cmVibrato);
            fn (Spec { "cmDrive", "Combo Drive", F, 0, 1, 0, nullptr }, p.cmDrive);
        }
    }

    juce::String ComboKeysEngine::paramIdPrefix (int layerIndex)
    {
        return "layer" + juce::String (layerIndex + 1) + "_ck_";
    }

    void ComboKeysEngine::addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex)
    {
        using namespace juce;
        constexpr int version = 1;
        const String idPrefix = paramIdPrefix (layerIndex);
        const String namePrefix = "Layer " + String (layerIndex + 1) + " Combo Keys ";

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

    void ComboKeysEngine::attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex)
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

    void ComboKeysEngine::prepare (double sampleRate, int maximumBlockSize)
    {
        synth.prepare (sampleRate, maximumBlockSize);
    }

    void ComboKeysEngine::reset()
    {
        synth.reset();
    }

    void ComboKeysEngine::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
        for (const auto& [value, field] : bindings) // atomic loads only
            *field = value->load();

        synth.setParams (params);
        synth.render (buffer, midi, numSamples);
    }
}
