#include "EmsEngine.h"

namespace CrazyDiamondMachine
{
    namespace
    {
        using namespace Ems;

        enum class Kind { Float, Int, Bool, Choice };

        struct Spec
        {
            juce::String key;  // STABLE: forms the parameter ID
            juce::String name;
            Kind kind;
            float min, max;
            float centre;      // skew centre for Float (0 = linear)
            const char* choices;
        };

        /**
            The single list of EMS parameters. Calls fn (spec, field) for each, where field
            is the matching Params member. Used both to build the layout (defaults come from
            a default-constructed Params) and to bind APVTS values. APPEND new entries only.
        */
        template <typename Fn>
        void forEachParam (Params& p, Fn&& fn)
        {
            const auto F = Kind::Float, I = Kind::Int, B = Kind::Bool, C = Kind::Choice;

            fn (Spec { "osc1Tune", "Osc 1 Tune", I, -24, 24, 0, nullptr }, p.osc1Tune);
            fn (Spec { "osc1Fine", "Osc 1 Fine", F, -50, 50, 0, nullptr }, p.osc1Fine);
            fn (Spec { "osc1Sine", "Osc 1 Sine", F, 0, 1, 0, nullptr }, p.osc1Sine);
            fn (Spec { "osc1Saw", "Osc 1 Saw", F, 0, 1, 0, nullptr }, p.osc1Saw);
            fn (Spec { "osc2Tune", "Osc 2 Tune", I, -24, 24, 0, nullptr }, p.osc2Tune);
            fn (Spec { "osc2Fine", "Osc 2 Fine", F, -50, 50, 0, nullptr }, p.osc2Fine);
            fn (Spec { "osc2Square", "Osc 2 Square", F, 0, 1, 0, nullptr }, p.osc2Square);
            fn (Spec { "osc2Tri", "Osc 2 Triangle", F, 0, 1, 0, nullptr }, p.osc2Tri);
            fn (Spec { "osc2Shape", "Osc 2 Shape", F, 0.05f, 0.95f, 0, nullptr }, p.osc2Shape);
            fn (Spec { "osc3KeyTrack", "Osc 3 Key Track", B, 0, 1, 0, nullptr }, p.osc3KeyTrack);
            fn (Spec { "osc3Tune", "Osc 3 Tune", I, -24, 24, 0, nullptr }, p.osc3Tune);
            fn (Spec { "osc3Rate", "Osc 3 Rate (Hz)", F, 0.05f, 500, 5.0f, nullptr }, p.osc3Rate);
            fn (Spec { "osc3Square", "Osc 3 Square", F, 0, 1, 0, nullptr }, p.osc3Square);
            fn (Spec { "osc3Tri", "Osc 3 Triangle", F, 0, 1, 0, nullptr }, p.osc3Tri);
            fn (Spec { "noiseColour", "Noise Colour", F, -1, 1, 0, nullptr }, p.noiseColour);

            fn (Spec { "cutoff", "Filter Cutoff", F, 20, 18000, 1000.0f, nullptr }, p.cutoff);
            fn (Spec { "resonance", "Filter Response", F, 0, 1, 0, nullptr }, p.resonance);
            fn (Spec { "filterKeyTrack", "Filter Key Track", F, 0, 1, 0, nullptr }, p.filterKeyTrack);

            fn (Spec { "envAttack", "Env Attack", F, 0.002f, 5, 0.3f, nullptr }, p.envAttack);
            fn (Spec { "envOn", "Env On", F, 0, 5, 0.5f, nullptr }, p.envOn);
            fn (Spec { "envDecay", "Env Decay", F, 0.002f, 10, 0.5f, nullptr }, p.envDecay);
            fn (Spec { "envOff", "Env Off", F, 0.002f, 5, 0.5f, nullptr }, p.envOff);
            fn (Spec { "envRepeat", "Env Repeat", B, 0, 1, 0, nullptr }, p.envRepeat);
            fn (Spec { "envVca", "Env > VCA", F, 0, 1, 0, nullptr }, p.envVca);

            fn (Spec { "reverbMix", "Spring Reverb Mix", F, 0, 1, 0, nullptr }, p.reverbMix);
            fn (Spec { "reverbDecay", "Spring Reverb Decay", F, 0, 1, 0, nullptr }, p.reverbDecay);
            fn (Spec { "reverbTone", "Spring Reverb Tone", F, 0, 1, 0, nullptr }, p.reverbTone);

            fn (Spec { "joyX", "Joystick X", F, -1, 1, 0, nullptr }, p.joyX);
            fn (Spec { "joyY", "Joystick Y", F, -1, 1, 0, nullptr }, p.joyY);
            fn (Spec { "joyXcc", "Joystick X MIDI CC (0 = off)", I, 0, 119, 0, nullptr }, p.joyXcc);
            fn (Spec { "joyYcc", "Joystick Y MIDI CC (0 = off)", I, 0, 119, 0, nullptr }, p.joyYcc);

            fn (Spec { "drift", "Drift", F, 0, 1, 0, nullptr }, p.drift);
            fn (Spec { "level", "Level", F, 0, 1, 0, nullptr }, p.level);

            fn (Spec { "seqOn", "Seq On", B, 0, 1, 0, nullptr }, p.seqOn);
            fn (Spec { "seqRun", "Seq Run", C, 0, 2, 0, "Free|Host Play|Key Held" }, p.seqRun);
            fn (Spec { "seqSteps", "Seq Steps", I, 1, 16, 0, nullptr }, p.seqSteps);
            fn (Spec { "seqRate", "Seq Rate", C, 0, 5, 0, "1/4|1/8|1/8T|1/16|1/16T|1/32" }, p.seqRate);
            fn (Spec { "seqGate", "Seq Gate Length", F, 0.05f, 1, 0, nullptr }, p.seqGate);
            fn (Spec { "seqTranspose", "Seq Key Transpose", B, 0, 1, 0, nullptr }, p.seqTranspose);
            fn (Spec { "seqFilterAmt", "Seq > Filter (oct)", F, 0, 4, 0, nullptr }, p.seqFilterAmt);

            for (int s = 0; s < numSources; ++s)
                for (int d = 0; d < numDestinations; ++d)
                    fn (Spec { juce::String ("pin_") + sourceKeys[s] + "_" + destKeys[d],
                               juce::String ("Pin ") + sourceNames[s] + " > " + destNames[d],
                               F, -1, 1, 0, nullptr },
                        p.pins[s][d]);

            for (int i = 0; i < maxSteps; ++i)
            {
                const auto n = juce::String (i + 1);
                fn (Spec { "stepOn" + n, "Step " + n + " On", B, 0, 1, 0, nullptr }, p.stepOn[i]);
                fn (Spec { "stepPitch" + n, "Step " + n + " Pitch", I, -24, 24, 0, nullptr }, p.stepPitch[i]);
                fn (Spec { "stepFilter" + n, "Step " + n + " Filter", F, 0, 1, 0, nullptr }, p.stepFilter[i]);
            }
        }
    }

    juce::String EmsEngine::paramIdPrefix (int layerIndex)
    {
        return "layer" + juce::String (layerIndex + 1) + "_ems_";
    }

    juce::String EmsEngine::pinParamId (int layerIndex, int source, int destination)
    {
        return paramIdPrefix (layerIndex) + "pin_" + sourceKeys[source] + "_" + destKeys[destination];
    }

    juce::String EmsEngine::stepParamId (int layerIndex, const char* kind, int step)
    {
        return paramIdPrefix (layerIndex) + "step" + kind + juce::String (step + 1);
    }

    void EmsEngine::addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex)
    {
        using namespace juce;
        constexpr int version = 1;
        const String idPrefix = paramIdPrefix (layerIndex);
        const String namePrefix = "Layer " + String (layerIndex + 1) + " EMS ";

        Params defaults;
        forEachParam (defaults, [&] (const Spec& s, float& field)
        {
            const ParameterID id { idPrefix + s.key, version };
            const String name = namePrefix + s.name;
            const float def = field;

            switch (s.kind)
            {
                case Kind::Choice:
                    layout.add (std::make_unique<AudioParameterChoice> (id, name, StringArray::fromTokens (s.choices, "|", ""), (int) def));
                    break;

                case Kind::Bool:
                    layout.add (std::make_unique<AudioParameterBool> (id, name, def >= 0.5f));
                    break;

                case Kind::Int:
                    layout.add (std::make_unique<AudioParameterInt> (id, name, (int) s.min, (int) s.max, (int) def));
                    break;

                case Kind::Float:
                default:
                {
                    NormalisableRange<float> range (s.min, s.max);
                    if (s.centre > s.min && s.centre < s.max && s.centre != 0.0f)
                        range.setSkewForCentre (s.centre);
                    layout.add (std::make_unique<AudioParameterFloat> (id, name, range, def));
                    break;
                }
            }
        });
    }

    void EmsEngine::attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex)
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

    void EmsEngine::prepare (double sampleRate, int maximumBlockSize)
    {
        synth.prepare (sampleRate, maximumBlockSize);
    }

    void EmsEngine::reset()
    {
        synth.reset();
    }

    void EmsEngine::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
        for (const auto& [value, field] : bindings) // atomic loads only: real-time safe
            *field = value->load();

        synth.setParams (params);
        synth.render (buffer, midi, numSamples);
    }
}
