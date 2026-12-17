#include "ParameterLayout.h"
#include "layers/Layer.h"
#include "dsp/fx/FxParams.h"

namespace CrazyDiamondMachine
{
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { ParamIDs::masterVolume, 1 },
                                                                 "Master Volume",
                                                                 juce::NormalisableRange<float> (-60.0f, 6.0f, 0.1f),
                                                                 0.0f,
                                                                 juce::AudioParameterFloatAttributes().withLabel ("dB")));

        for (int i = 0; i < layerCount; ++i)
            Layer::addParameters (layout, i);

        // Global effects: IDs "fx_<key>" (stable, never rename).
        Fx::Params fxDefaults;
        Fx::forEachFxParam (fxDefaults, [&layout] (const Fx::Spec& s, float& field)
        {
            using namespace juce;
            const ParameterID id { String ("fx_") + s.key, 1 };
            const String name = String ("FX ") + s.name;

            switch (s.kind)
            {
                case Fx::Kind::Choice:
                    layout.add (std::make_unique<AudioParameterChoice> (id, name, StringArray::fromTokens (s.choices, "|", ""), (int) field));
                    break;
                case Fx::Kind::Bool:
                    layout.add (std::make_unique<AudioParameterBool> (id, name, field >= 0.5f));
                    break;
                case Fx::Kind::Float:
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

        return layout;
    }
}
