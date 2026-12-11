#include "AnalogEngine.h"

namespace CrazyDiamondMachine
{
    namespace
    {
        using Analog::Params;

        enum class Kind { Float, Int, Bool, Choice };

        struct Spec
        {
            const char* key;      // STABLE: forms the parameter ID. Never rename.
            const char* name;
            Kind kind;
            float min, max, def;
            float centre;         // skew centre for Float (<= min or 0 means linear)
            const char* choices;  // '|' separated, for Choice
            float Params::* field;
        };

        constexpr const char* waves = "Saw|Pulse|Triangle";
        constexpr const char* lfoShapes = "Triangle|Sine|Saw|Square|S&H";

        // Defaults must match Analog::Params. APPEND new entries only.
        const Spec specs[] = {
            { "model",            "Model",              Kind::Choice, 0, 2, 0, 0, "MINI|ARP|PROPHET", &Params::model },

            { "osc1Wave",         "Osc 1 Wave",         Kind::Choice, 0, 2, 0, 0, waves, &Params::osc1Wave },
            { "osc1Level",        "Osc 1 Level",        Kind::Float,  0, 1, 1.0f, 0, nullptr, &Params::osc1Level },
            { "osc2Wave",         "Osc 2 Wave",         Kind::Choice, 0, 2, 0, 0, waves, &Params::osc2Wave },
            { "osc2Level",        "Osc 2 Level",        Kind::Float,  0, 1, 0.7f, 0, nullptr, &Params::osc2Level },
            { "osc2Semi",         "Osc 2 Semi",         Kind::Int,  -24, 24, 0, 0, nullptr, &Params::osc2Semi },
            { "osc2Fine",         "Osc 2 Fine",         Kind::Float, -50, 50, 7.0f, 0, nullptr, &Params::osc2Fine },
            { "osc3Wave",         "Osc 3 Wave",         Kind::Choice, 0, 2, 2, 0, waves, &Params::osc3Wave },
            { "osc3Level",        "Osc 3 Level",        Kind::Float,  0, 1, 0.0f, 0, nullptr, &Params::osc3Level },
            { "osc3Semi",         "Osc 3 Semi",         Kind::Int,  -24, 24, -12, 0, nullptr, &Params::osc3Semi },
            { "osc3Fine",         "Osc 3 Fine",         Kind::Float, -50, 50, -4.0f, 0, nullptr, &Params::osc3Fine },
            { "noiseLevel",       "Noise Level",        Kind::Float,  0, 1, 0.0f, 0, nullptr, &Params::noiseLevel },
            { "pulseWidth",       "Pulse Width",        Kind::Float, 0.05f, 0.95f, 0.5f, 0, nullptr, &Params::pulseWidth },
            { "pwmAmount",        "PWM (LFO 1)",        Kind::Float,  0, 1, 0.0f, 0, nullptr, &Params::pwmAmount },
            { "sync",             "Osc Sync",           Kind::Bool,   0, 1, 0, 0, nullptr, &Params::sync },

            { "cutoff",           "Cutoff",             Kind::Float, 20, 20000, 1800.0f, 1000.0f, nullptr, &Params::cutoff },
            { "resonance",        "Resonance",          Kind::Float,  0, 1, 0.25f, 0, nullptr, &Params::resonance },
            { "drive",            "Drive",              Kind::Float,  0, 1, 0.2f, 0, nullptr, &Params::drive },
            { "filterEnvAmount",  "Filter Env Amount",  Kind::Float, -1, 1, 0.45f, 0, nullptr, &Params::filterEnvAmount },
            { "keyTrack",         "Key Track",          Kind::Float,  0, 1, 0.5f, 0, nullptr, &Params::keyTrack },

            { "fAttack",          "Filter Attack",      Kind::Float, 0.001f, 10, 0.005f, 0.3f, nullptr, &Params::fAttack },
            { "fDecay",           "Filter Decay",       Kind::Float, 0.001f, 10, 0.5f, 0.5f, nullptr, &Params::fDecay },
            { "fSustain",         "Filter Sustain",     Kind::Float,  0, 1, 0.3f, 0, nullptr, &Params::fSustain },
            { "fRelease",         "Filter Release",     Kind::Float, 0.001f, 10, 0.5f, 0.5f, nullptr, &Params::fRelease },
            { "aAttack",          "Amp Attack",         Kind::Float, 0.001f, 10, 0.005f, 0.3f, nullptr, &Params::aAttack },
            { "aDecay",           "Amp Decay",          Kind::Float, 0.001f, 10, 0.3f, 0.5f, nullptr, &Params::aDecay },
            { "aSustain",         "Amp Sustain",        Kind::Float,  0, 1, 0.8f, 0, nullptr, &Params::aSustain },
            { "aRelease",         "Amp Release",        Kind::Float, 0.001f, 10, 0.3f, 0.5f, nullptr, &Params::aRelease },
            { "miniDecayRelease", "MINI Decay Switch",  Kind::Bool,   0, 1, 1, 0, nullptr, &Params::miniDecayRelease },

            { "glide",            "Glide",              Kind::Float,  0, 2, 0.0f, 0.3f, nullptr, &Params::glide },
            { "legato",           "Legato",             Kind::Bool,   0, 1, 1, 0, nullptr, &Params::legato },
            { "arpSoloist",       "ARP Pro Soloist",    Kind::Bool,   0, 1, 0, 0, nullptr, &Params::arpSoloist },

            { "voices",           "Voices",             Kind::Int,    5, 10, 5, 0, nullptr, &Params::voices },
            { "unison",           "Unison",             Kind::Bool,   0, 1, 0, 0, nullptr, &Params::unison },
            { "unisonDetune",     "Unison Detune",      Kind::Float,  0, 1, 0.3f, 0, nullptr, &Params::unisonDetune },
            { "pmFilterEnv",      "PolyMod Filt Env",   Kind::Float,  0, 1, 0.0f, 0, nullptr, &Params::pmFilterEnv },
            { "pmOscB",           "PolyMod Osc B",      Kind::Float,  0, 1, 0.0f, 0, nullptr, &Params::pmOscB },
            { "pmToFreq",         "PolyMod > Freq A",   Kind::Bool,   0, 1, 1, 0, nullptr, &Params::pmToFreq },
            { "pmToPW",           "PolyMod > PW A",     Kind::Bool,   0, 1, 0, 0, nullptr, &Params::pmToPW },
            { "pmToFilter",       "PolyMod > Filter",   Kind::Bool,   0, 1, 0, 0, nullptr, &Params::pmToFilter },
            { "slop",             "Slop",               Kind::Float,  0, 1, 0.3f, 0, nullptr, &Params::slop },

            { "lfo1Rate",         "LFO 1 Rate",         Kind::Float, 0.05f, 30, 5.0f, 3.0f, nullptr, &Params::lfo1Rate },
            { "lfo1Shape",        "LFO 1 Shape",        Kind::Choice, 0, 4, 0, 0, lfoShapes, &Params::lfo1Shape },
            { "lfo1Pitch",        "LFO 1 > Pitch",      Kind::Float,  0, 12, 0.4f, 1.0f, nullptr, &Params::lfo1Pitch },
            { "lfo1Cutoff",       "LFO 1 > Cutoff",     Kind::Float,  0, 4, 0.0f, 0, nullptr, &Params::lfo1Cutoff },
            { "lfo2Rate",         "LFO 2 Rate",         Kind::Float, 0.05f, 30, 0.5f, 3.0f, nullptr, &Params::lfo2Rate },
            { "lfo2Shape",        "LFO 2 Shape",        Kind::Choice, 0, 4, 1, 0, lfoShapes, &Params::lfo2Shape },
            { "lfo2Pitch",        "LFO 2 > Pitch",      Kind::Float,  0, 12, 0.0f, 1.0f, nullptr, &Params::lfo2Pitch },
            { "lfo2Cutoff",       "LFO 2 > Cutoff",     Kind::Float,  0, 4, 0.0f, 0, nullptr, &Params::lfo2Cutoff },
            { "lfo2Amp",          "LFO 2 > Amp",        Kind::Float,  0, 1, 0.0f, 0, nullptr, &Params::lfo2Amp },

            { "wheelLfo",         "Mod Wheel > LFO 1",  Kind::Float,  0, 1, 1.0f, 0, nullptr, &Params::wheelLfo },
            { "wheelCutoff",      "Mod Wheel > Cutoff", Kind::Float,  0, 4, 0.0f, 0, nullptr, &Params::wheelCutoff },
            { "atVibrato",        "Aftertouch > Vibrato", Kind::Float, 0, 2, 0.0f, 0, nullptr, &Params::atVibrato },
            { "atCutoff",         "Aftertouch > Cutoff",  Kind::Float, 0, 4, 0.0f, 0, nullptr, &Params::atCutoff },
            { "velAmp",           "Velocity > Amp",     Kind::Float,  0, 1, 0.5f, 0, nullptr, &Params::velAmp },
            { "velCutoff",        "Velocity > Cutoff",  Kind::Float,  0, 4, 0.5f, 0, nullptr, &Params::velCutoff },
            { "bendRange",        "Bend Range",         Kind::Int,    2, 12, 2, 0, nullptr, &Params::bendRange },

            { "age",              "Age",                Kind::Float,  0, 1, 0.2f, 0, nullptr, &Params::age },
            { "level",            "Level",              Kind::Float,  0, 1, 0.8f, 0, nullptr, &Params::level },
        };
    }

    juce::String AnalogEngine::paramIdPrefix (int layerIndex)
    {
        return "layer" + juce::String (layerIndex + 1) + "_an_";
    }

    void AnalogEngine::addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex)
    {
        using namespace juce;
        constexpr int version = 1;
        const String idPrefix = paramIdPrefix (layerIndex);
        const String namePrefix = "Layer " + String (layerIndex + 1) + " Analog ";

        for (const auto& s : specs)
        {
            const ParameterID id { idPrefix + s.key, version };
            const String name = namePrefix + s.name;

            switch (s.kind)
            {
                case Kind::Choice:
                    layout.add (std::make_unique<AudioParameterChoice> (id, name, StringArray::fromTokens (s.choices, "|", ""), (int) s.def));
                    break;

                case Kind::Bool:
                    layout.add (std::make_unique<AudioParameterBool> (id, name, s.def >= 0.5f));
                    break;

                case Kind::Int:
                    layout.add (std::make_unique<AudioParameterInt> (id, name, (int) s.min, (int) s.max, (int) s.def));
                    break;

                case Kind::Float:
                default:
                {
                    NormalisableRange<float> range (s.min, s.max);
                    if (s.centre > s.min && s.centre < s.max && s.centre != 0.0f)
                        range.setSkewForCentre (s.centre);

                    layout.add (std::make_unique<AudioParameterFloat> (id, name, range, s.def));
                    break;
                }
            }
        }
    }

    void AnalogEngine::attachToParameters (juce::AudioProcessorValueTreeState& apvts, int layerIndex)
    {
        const auto prefix = paramIdPrefix (layerIndex);
        paramPointers.clear();

        for (const auto& s : specs)
        {
            auto* p = apvts.getRawParameterValue (prefix + s.key);
            jassert (p != nullptr);
            paramPointers.push_back (p);
        }
    }

    void AnalogEngine::prepare (double sampleRate, int maximumBlockSize)
    {
        synth.prepare (sampleRate, maximumBlockSize);
    }

    void AnalogEngine::reset()
    {
        synth.reset();
    }

    void AnalogEngine::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
        // Snapshot parameters (atomic loads only: real-time safe).
        size_t i = 0;
        for (const auto& s : specs)
        {
            if (i < paramPointers.size() && paramPointers[i] != nullptr)
                params.*(s.field) = paramPointers[i]->load();
            ++i;
        }

        synth.setParams (params);
        synth.render (buffer, midi, numSamples);
    }
}
