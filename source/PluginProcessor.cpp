#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace CrazyDiamondMachine
{
    static std::array<std::unique_ptr<Layer>, PluginProcessor::numLayers> makeLayers()
    {
        std::array<std::unique_ptr<Layer>, PluginProcessor::numLayers> result;
        for (int i = 0; i < PluginProcessor::numLayers; ++i)
            result[(size_t) i] = std::make_unique<Layer> (i);
        return result;
    }

    PluginProcessor::PluginProcessor()
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          layers (makeLayers()),
          apvts (*this, nullptr, "CrazyDiamondMachineState", createParameterLayout())
    {
        for (auto& layer : layers)
            layer->attachToParameters (apvts);

        masterVolumeParam = apvts.getRawParameterValue (ParamIDs::masterVolume);
        jassert (masterVolumeParam != nullptr);

        Fx::forEachFxParam (fxParams, [this] (const Fx::Spec& s, float& field)
        {
            auto* value = apvts.getRawParameterValue (juce::String ("fx_") + s.key);
            jassert (value != nullptr);
            if (value != nullptr)
                fxBindings.emplace_back (value, &field);
        });
    }

    PluginProcessor::~PluginProcessor() = default;

    juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { ParamIDs::masterVolume, 1 },
                                                                 "Master Volume",
                                                                 juce::NormalisableRange<float> (-60.0f, 6.0f, 0.1f),
                                                                 0.0f,
                                                                 juce::AudioParameterFloatAttributes().withLabel ("dB")));

        for (int i = 0; i < numLayers; ++i)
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

    void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
    {
        maxChunkSize = juce::jmax (1, samplesPerBlock);

        for (auto& layer : layers)
            layer->prepare (sampleRate, maxChunkSize);

        fxChain.prepare (sampleRate, maxChunkSize);

        masterGain.reset (sampleRate, 0.02);
        masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (masterVolumeParam->load(), -60.0f));
    }

    void PluginProcessor::releaseResources()
    {
        for (auto& layer : layers)
            layer->reset();
        fxChain.reset();
    }

    bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
    {
        const auto& out = layouts.getMainOutputChannelSet();
        if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
            return false;

        return layouts.getMainInputChannelSet().isDisabled();
    }

    void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
    {
        juce::ScopedNoDenormals noDenormals;

        buffer.clear();

        const int numSamples = buffer.getNumSamples();
        if (maxChunkSize <= 0 || numSamples <= 0)
            return;

        // Host tempo and song position (getPosition() is a plain value query: real-time safe).
        Transport transport;
        if (auto* playHead = getPlayHead())
        {
            if (const auto position = playHead->getPosition())
            {
                if (const auto bpm = position->getBpm())
                    transport.bpm = *bpm;
                if (const auto ppq = position->getPpqPosition())
                {
                    transport.ppqPosition = *ppq;
                    transport.hasPpq = true;
                }
                transport.isPlaying = position->getIsPlaying();
            }
        }

        // Hosts may occasionally send blocks larger than announced: process in chunks
        // that fit the pre-allocated layer buffers instead of reallocating.
        for (int start = 0; start < numSamples; start += maxChunkSize)
        {
            const int num = juce::jmin (maxChunkSize, numSamples - start);

            for (auto& layer : layers)
                layer->process (buffer, start, num, midi, transport);
        }

        // Global effects chain (atomic loads only).
        for (const auto& [value, field] : fxBindings)
            *field = value->load();
        fxChain.setParams (fxParams);
        fxChain.setTempo (transport.bpm);
        fxChain.process (buffer.getWritePointer (0), buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr, numSamples);

        masterGain.setTargetValue (juce::Decibels::decibelsToGain (masterVolumeParam->load(), -60.0f));

        const int numChannels = buffer.getNumChannels();
        for (int i = 0; i < numSamples; ++i)
        {
            const float g = masterGain.getNextValue();
            for (int ch = 0; ch < numChannels; ++ch)
                buffer.getWritePointer (ch)[i] *= g;
        }
    }

    juce::AudioProcessorEditor* PluginProcessor::createEditor()
    {
        return new PluginEditor (*this);
    }

    void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
    {
        auto state = apvts.copyState();
        if (auto xml = state.createXml())
            copyXmlToBinary (*xml, destData);
    }

    void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
    {
        if (auto xml = getXmlFromBinary (data, sizeInBytes))
            if (xml->hasTagName (apvts.state.getType()))
            {
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
                for (auto& layer : layers)
                    layer->onStateRestored();
            }
    }
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CrazyDiamondMachine::PluginProcessor();
}
