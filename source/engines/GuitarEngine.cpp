#include "GuitarEngine.h"

namespace CrazyDiamondMachine
{
    namespace
    {
        using namespace Guitar;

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

        /** The single list of Guitar parameters (defaults come from Params). APPEND only. */
        template <typename Fn>
        void forEachParam (Params& p, Fn&& fn)
        {
            const auto F = Kind::Float, B = Kind::Bool, C = Kind::Choice, I = Kind::Int;

            fn (Spec { "pickup", "Pickup", C, 0, 4, 0, pickupNames }, p.pickup);
            fn (Spec { "pickPosition", "Pick Position", F, 0.03f, 0.5f, 0, nullptr }, p.pickPosition);
            fn (Spec { "pickBrightness", "Pick Brightness", F, 0, 1, 0, nullptr }, p.pickBrightness);
            fn (Spec { "sustain", "Sustain", F, 0.5f, 20, 5, nullptr }, p.sustain);
            fn (Spec { "damping", "String Damping", F, 0, 1, 0, nullptr }, p.damping);
            fn (Spec { "body", "Body Resonance", F, 0, 1, 0, nullptr }, p.body);

            fn (Spec { "bloom", "Feedback Bloom", F, 0, 1, 0, nullptr }, p.bloom);
            fn (Spec { "bloomTime", "Bloom Time", F, 0.3f, 6, 1.5f, nullptr }, p.bloomTime);
            fn (Spec { "bloomHarmonic", "Bloom Harmonic", C, 0, 2, 0, bloomHarmonicNames }, p.bloomHarmonic);

            fn (Spec { "pickMode", "Pick Mode", C, 0, 1, 0, pickModeNames }, p.pickMode);
            fn (Spec { "glide", "Slide Time", F, 0.005f, 0.5f, 0.08f, nullptr }, p.glide);
            fn (Spec { "bendRange", "Bend Range", I, 2, 12, 0, nullptr }, p.bendRange);
            fn (Spec { "vibratoRate", "Vibrato Rate", F, 2, 9, 0, nullptr }, p.vibratoRate);
            fn (Spec { "vibratoDepth", "Vibrato Depth", F, 0, 100, 0, nullptr }, p.vibratoDepth);
            fn (Spec { "wheelVibrato", "Wheel > Vibrato", F, 0, 1, 0, nullptr }, p.wheelVibrato);
            fn (Spec { "aftertouchVibrato", "Aftertouch > Vibrato", F, 0, 1, 0, nullptr }, p.aftertouchVibrato);

            fn (Spec { "compressor", "Compressor", F, 0, 1, 0, nullptr }, p.compressor);
            fn (Spec { "driveType", "Drive Type", C, 0, 1, 0, driveTypeNames }, p.driveType);
            fn (Spec { "drive", "Drive", F, 0, 1, 0, nullptr }, p.drive);
            fn (Spec { "driveTone", "Drive Tone", F, -1, 1, 0, nullptr }, p.driveTone);
            fn (Spec { "ampGain", "Amp Gain", F, 0, 1, 0, nullptr }, p.ampGain);
            fn (Spec { "bass", "Bass", F, -1, 1, 0, nullptr }, p.bass);
            fn (Spec { "middle", "Middle", F, -1, 1, 0, nullptr }, p.middle);
            fn (Spec { "treble", "Treble", F, -1, 1, 0, nullptr }, p.treble);
            fn (Spec { "presence", "Presence", F, 0, 1, 0, nullptr }, p.presence);
            fn (Spec { "master", "Master", F, 0, 1, 0, nullptr }, p.master);
            fn (Spec { "cabinet", "4x12 Cabinet", B, 0, 1, 0, nullptr }, p.cabinet);

            fn (Spec { "echoSync", "Echo Sync", C, 0, 5, 0, echoSyncNames }, p.echoSync);
            fn (Spec { "echoTime", "Echo Time", F, 0.05f, 1.5f, 0.45f, nullptr }, p.echoTime);
            fn (Spec { "echoFeedback", "Echo Feedback", F, 0, 0.95f, 0, nullptr }, p.echoFeedback);
            fn (Spec { "echoMix", "Echo Mix", F, 0, 1, 0, nullptr }, p.echoMix);
            fn (Spec { "echoWow", "Echo Wow/Flutter", F, 0, 1, 0, nullptr }, p.echoWow);
            fn (Spec { "echoTone", "Echo Tone", F, -1, 1, 0, nullptr }, p.echoTone);
            fn (Spec { "reverbMix", "Reverb Mix", F, 0, 1, 0, nullptr }, p.reverbMix);
            fn (Spec { "reverbSize", "Reverb Size", F, 0, 1, 0, nullptr }, p.reverbSize);

            fn (Spec { "level", "Level", F, 0, 1, 0, nullptr }, p.level);
        }
    }

    juce::String GuitarEngine::paramIdPrefix (int layerIndex)
    {
        return "layer" + juce::String (layerIndex + 1) + "_gt_";
    }

    void GuitarEngine::addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex)
    {
        using namespace juce;
        constexpr int version = 1;
        const String idPrefix = paramIdPrefix (layerIndex);
        const String namePrefix = "Layer " + String (layerIndex + 1) + " Guitar ";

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

    void GuitarEngine::applyPreset (juce::AudioProcessorValueTreeState& apvts, int layerIndex, Guitar::Preset preset)
    {
        const auto prefix = paramIdPrefix (layerIndex);
        auto values = Guitar::makePreset (preset);

        forEachParam (values, [&] (const Spec& s, float& field)
        {
            if (auto* param = apvts.getParameter (prefix + s.key))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->convertTo0to1 (field));
                param->endChangeGesture();
            }
        });
    }

    std::vector<std::pair<juce::String, float>> GuitarEngine::getValues (int layerIndex, Guitar::Params values)
    {
        const auto prefix = paramIdPrefix (layerIndex);
        std::vector<std::pair<juce::String, float>> result;
        forEachParam (values, [&] (const Spec& s, float& field) { result.emplace_back (prefix + s.key, field); });
        return result;
    }

    void GuitarEngine::attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex)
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

    void GuitarEngine::prepare (double sampleRate, int maximumBlockSize)
    {
        synth.prepare (sampleRate, maximumBlockSize);
    }

    void GuitarEngine::reset()
    {
        synth.reset();
    }

    void GuitarEngine::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
        for (const auto& [value, field] : bindings) // atomic loads only
            *field = value->load();

        synth.setParams (params);
        synth.render (buffer, midi, numSamples);
    }
}
