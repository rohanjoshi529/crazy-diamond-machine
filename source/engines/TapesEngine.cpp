#include "TapesEngine.h"

namespace CrazyDiamondMachine
{
    namespace
    {
        using namespace Tapes;

        enum class Kind { Float, Bool, Choice };

        struct Spec
        {
            juce::String key;  // STABLE: forms the parameter ID
            juce::String name;
            Kind kind;
            float min, max;
            float centre;      // skew centre for Float (0 = linear)
            const char* choices;
        };

        /** The single list of Tapes parameters (defaults come from Params). APPEND only. */
        template <typename Fn>
        void forEachParam (Params& p, Fn&& fn)
        {
            const auto F = Kind::Float, B = Kind::Bool, C = Kind::Choice;

            fn (Spec { "voice", "Voice", C, 0, (float) (numVoices - 1), 0, voiceNames }, p.voice);
            fn (Spec { "source", "Source", C, 0, 1, 0, "Synthesis|Samples" }, p.source);
            fn (Spec { "velocity", "Velocity", B, 0, 1, 0, nullptr }, p.velocity);
            fn (Spec { "attack", "Extra Attack", F, 0, 1, 0.2f, nullptr }, p.attack);
            fn (Spec { "release", "Release", F, 0.02f, 3, 0.4f, nullptr }, p.release);
            fn (Spec { "tapeLimit", "8 Second Tape", B, 0, 1, 0, nullptr }, p.tapeLimit);
            fn (Spec { "wow", "Wow", F, 0, 1, 0, nullptr }, p.wow);
            fn (Spec { "flutter", "Flutter", F, 0, 1, 0, nullptr }, p.flutter);
            fn (Spec { "saturation", "Tape Saturation", F, 0, 1, 0, nullptr }, p.saturation);
            fn (Spec { "hiss", "Hiss", F, 0, 1, 0, nullptr }, p.hiss);
            fn (Spec { "condition", "Tape Condition", F, 0, 1, 0, nullptr }, p.condition);
            fn (Spec { "speed", "Speed", F, -1, 1, 0, nullptr }, p.speed);
            fn (Spec { "tone", "Tone", F, -1, 1, 0, nullptr }, p.tone);
            fn (Spec { "level", "Level", F, 0, 1, 0, nullptr }, p.level);
        }
    }

    juce::String TapesEngine::paramIdPrefix (int layerIndex)
    {
        return "layer" + juce::String (layerIndex + 1) + "_tp_";
    }

    juce::Identifier TapesEngine::folderPropertyId (int layerIndex)
    {
        return juce::Identifier ("layer" + juce::String (layerIndex + 1) + "_tapes_folder");
    }

    void TapesEngine::addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex)
    {
        using namespace juce;
        constexpr int version = 1;
        const String idPrefix = paramIdPrefix (layerIndex);
        const String namePrefix = "Layer " + String (layerIndex + 1) + " Tapes ";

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

    void TapesEngine::attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex)
    {
        state = &apvts;
        layer = layerIndex;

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

    void TapesEngine::onStateRestored()
    {
        if (state == nullptr)
            return;

        const auto path = state->state.getProperty (folderPropertyId (layer)).toString();
        if (path != library.getLoadedFolder())
            library.requestLoad (path.isNotEmpty() ? juce::File (path) : juce::File());
    }

    void TapesEngine::setSampleFolder (const juce::File& folder)
    {
        if (state != nullptr)
            state->state.setProperty (folderPropertyId (layer), folder.getFullPathName(), nullptr);

        library.requestLoad (folder);
    }

    juce::String TapesEngine::getSampleFolder() const
    {
        return library.getLoadedFolder();
    }

    juce::String TapesEngine::getStatusText() const
    {
        switch (library.getStatus())
        {
            case Tapes::TapeSampleLibrary::Status::Loading: return "Loading samples...";
            case Tapes::TapeSampleLibrary::Status::Ready:   return juce::String (library.getNumLoaded()) + " samples loaded";
            case Tapes::TapeSampleLibrary::Status::Failed:  return "Load failed: " + library.getLastError();
            case Tapes::TapeSampleLibrary::Status::Empty:
            default:                                        return "No samples loaded (Source = Samples falls back to synthesis)";
        }
    }

    void TapesEngine::prepare (double sampleRate, int maximumBlockSize)
    {
        synth.prepare (sampleRate, maximumBlockSize);
    }

    void TapesEngine::reset()
    {
        synth.reset();
    }

    void TapesEngine::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
        for (const auto& [value, field] : bindings) // atomic loads only
            *field = value->load();

        synth.setParams (params);
        synth.setSampleSet (library.acquireForBlock());
        synth.render (buffer, midi, numSamples);
        synth.setSampleSet (nullptr);
        library.releaseBlock();
    }
}
