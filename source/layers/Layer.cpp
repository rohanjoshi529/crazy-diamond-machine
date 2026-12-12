#include "Layer.h"
#include "engines/EngineRegistry.h"
#include <cmath>

namespace CrazyDiamondMachine
{
    namespace LayerParamIDs
    {
        static juce::String make (int layerIndex, const char* name)
        {
            return "layer" + juce::String (layerIndex + 1) + "_" + name;
        }

        juce::String enabled (int i) { return make (i, "enabled"); }
        juce::String engine  (int i) { return make (i, "engine"); }
        juce::String volume  (int i) { return make (i, "volume"); }
        juce::String pan     (int i) { return make (i, "pan"); }
        juce::String keyLow  (int i) { return make (i, "keyLow"); }
        juce::String keyHigh (int i) { return make (i, "keyHigh"); }
    }

    Layer::Layer (int layerIndex) : index (layerIndex)
    {
        for (int i = 0; i < EngineRegistry::getNumEngines(); ++i)
            engines.push_back (EngineRegistry::createEngine (i));
    }

    void Layer::addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex)
    {
        using namespace juce;
        const String prefix = "Layer " + String (layerIndex + 1) + " ";
        constexpr int version = 1;

        layout.add (std::make_unique<AudioParameterBool> (ParameterID { LayerParamIDs::enabled (layerIndex), version },
                                                          prefix + "On", layerIndex == 0));

        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { LayerParamIDs::engine (layerIndex), version },
                                                            prefix + "Engine", EngineRegistry::getEngineNames(),
                                                            layerIndex == 0 ? 1 : 0)); // layer 1 defaults to Analog

        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { LayerParamIDs::volume (layerIndex), version },
                                                           prefix + "Volume",
                                                           NormalisableRange<float> (-60.0f, 6.0f, 0.1f),
                                                           0.0f,
                                                           AudioParameterFloatAttributes().withLabel ("dB")));

        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { LayerParamIDs::pan (layerIndex), version },
                                                           prefix + "Pan",
                                                           NormalisableRange<float> (-1.0f, 1.0f, 0.01f),
                                                           0.0f));

        layout.add (std::make_unique<AudioParameterInt> (ParameterID { LayerParamIDs::keyLow (layerIndex), version },
                                                         prefix + "Key Low", 0, 127, 0));

        layout.add (std::make_unique<AudioParameterInt> (ParameterID { LayerParamIDs::keyHigh (layerIndex), version },
                                                         prefix + "Key High", 0, 127, 127));

        // Each engine's own parameters, per layer.
        EngineRegistry::addParameters (layout, layerIndex);
    }

    void Layer::attachToParameters (juce::AudioProcessorValueTreeState& apvts)
    {
        enabledParam = apvts.getRawParameterValue (LayerParamIDs::enabled (index));
        engineParam  = apvts.getRawParameterValue (LayerParamIDs::engine (index));
        volumeParam  = apvts.getRawParameterValue (LayerParamIDs::volume (index));
        panParam     = apvts.getRawParameterValue (LayerParamIDs::pan (index));
        keyLowParam  = apvts.getRawParameterValue (LayerParamIDs::keyLow (index));
        keyHighParam = apvts.getRawParameterValue (LayerParamIDs::keyHigh (index));

        jassert (enabledParam && engineParam && volumeParam && panParam && keyLowParam && keyHighParam);

        for (auto& e : engines)
            e->attachToParameters (apvts, index);
    }

    void Layer::prepare (double sampleRate, int maximumBlockSize)
    {
        const int blockSize = juce::jmax (1, maximumBlockSize);
        preparedSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

        scratch.setSize (2, blockSize, false, true, false);
        layerMidi.ensureSize (4096);

        for (auto& e : engines)
            e->prepare (sampleRate, blockSize);

        gainLeft.reset (sampleRate, 0.02);
        gainRight.reset (sampleRate, 0.02);
        gainLeft.setCurrentAndTargetValue (0.0f);
        gainRight.setCurrentAndTargetValue (0.0f);
    }

    void Layer::reset()
    {
        for (auto& e : engines)
            e->reset();
    }

    void Layer::onStateRestored()
    {
        for (auto& e : engines)
            e->onStateRestored();
    }

    void Layer::process (juce::AudioBuffer<float>& output, int startSample, int numSamples,
                         const juce::MidiBuffer& midi, const Transport& transport)
    {
        if (enabledParam == nullptr || numSamples <= 0 || numSamples > scratch.getNumSamples())
            return;

        const bool enabled = enabledParam->load() >= 0.5f;

        if (! enabled)
        {
            if (wasEnabled)
                engines[(size_t) currentEngine]->reset();

            wasEnabled = false;
            return;
        }

        wasEnabled = true;

        // Engine swap: silence the outgoing engine, then switch index. No allocation.
        const int requested = juce::jlimit (0, (int) engines.size() - 1, (int) engineParam->load());
        if (requested != currentEngine)
        {
            engines[(size_t) currentEngine]->reset();
            currentEngine = requested;
        }

        // Key range (split). Note-ons outside the range are dropped; note-offs always pass
        // so that changing the range while holding notes never leaves stuck notes.
        int low  = (int) keyLowParam->load();
        int high = (int) keyHighParam->load();
        if (low > high)
            std::swap (low, high);

        layerMidi.clear();
        const int endSample = startSample + numSamples;

        for (const auto metadata : midi)
        {
            const int pos = metadata.samplePosition;
            if (pos < startSample || pos >= endSample || metadata.numBytes < 1)
                continue;

            const auto* data = metadata.data;

            if (data[0] == 0xF0) // skip SysEx: engines don't need it, and it could grow the buffer
                continue;

            const bool isNoteOn = (data[0] & 0xF0) == 0x90 && metadata.numBytes >= 3 && data[2] > 0;
            if (isNoteOn && (data[1] < low || data[1] > high))
                continue;

            layerMidi.addEvent (data, metadata.numBytes, pos - startSample);
        }

        // Render the engine into the layer's own scratch buffer.
        scratch.clear (0, numSamples);
        // Transport for this chunk: advance the song position to the chunk's first sample.
        Transport chunkTransport = transport;
        if (chunkTransport.hasPpq)
            chunkTransport.ppqPosition += startSample / preparedSampleRate * chunkTransport.bpm / 60.0;

        auto& engine = *engines[(size_t) currentEngine];
        engine.setTransport (chunkTransport);
        engine.render (scratch, layerMidi, numSamples);

        // Volume + equal-power pan.
        const float gain  = juce::Decibels::decibelsToGain (volumeParam->load(), -60.0f);
        const float angle = (panParam->load() + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        gainLeft.setTargetValue  (gain * std::cos (angle) * juce::MathConstants<float>::sqrt2);
        gainRight.setTargetValue (gain * std::sin (angle) * juce::MathConstants<float>::sqrt2);

        const auto* inL = scratch.getReadPointer (0);
        const auto* inR = scratch.getReadPointer (1);
        const int outChannels = output.getNumChannels();

        if (outChannels >= 2)
        {
            auto* outL = output.getWritePointer (0, startSample);
            auto* outR = output.getWritePointer (1, startSample);

            for (int i = 0; i < numSamples; ++i)
            {
                outL[i] += inL[i] * gainLeft.getNextValue();
                outR[i] += inR[i] * gainRight.getNextValue();
            }
        }
        else if (outChannels == 1)
        {
            auto* out = output.getWritePointer (0, startSample);

            for (int i = 0; i < numSamples; ++i)
                out[i] += 0.5f * (inL[i] * gainLeft.getNextValue() + inR[i] * gainRight.getNextValue());
        }
    }
}
