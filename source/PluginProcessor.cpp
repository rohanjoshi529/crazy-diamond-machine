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

        presets = std::make_unique<PresetManager> (apvts, [this]
        {
            for (auto& layer : layers)
                layer->onStateRestored();
        });
        presets->applyGate = [this] (std::function<void()> apply) { requestStateChange (std::move (apply)); };
    }

    PluginProcessor::~PluginProcessor()
    {
        stopTimer();
    }

    void PluginProcessor::resetSound() noexcept
    {
        for (auto& layer : layers)
            layer->reset();
        fxChain.reset();
    }

    void PluginProcessor::requestStateChange (std::function<void()> apply)
    {
        const auto now = juce::Time::getMillisecondCounter();
        const bool running = prepared.load() && now - lastBlockTime.load() < 250;

        if (! running)
        {
            apply();
            restartRequested = true;
            return;
        }

        pendingApply = std::move (apply); // a newer load replaces one still waiting
        pendingSince = now;
        muteRequested = true;
        startTimer (4);
    }

    void PluginProcessor::servicePendingStateChange()
    {
        if (pendingApply == nullptr)
        {
            stopTimer();
            return;
        }

        const auto now = juce::Time::getMillisecondCounter();
        const bool running = prepared.load() && now - lastBlockTime.load() < 250;

        if (audioMuted.load() || ! running || now - pendingSince > 300)
        {
            auto apply = std::move (pendingApply);
            pendingApply = nullptr;
            apply();

            // Order matters: the audio thread reads muteRequested first, then restartRequested.
            restartRequested = true;
            muteRequested = false;
            stopTimer();
        }
    }

    void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
    {
        maxChunkSize = juce::jmax (1, samplesPerBlock);

        for (auto& layer : layers)
            layer->prepare (sampleRate, maxChunkSize);

        fxChain.prepare (sampleRate, maxChunkSize);

        masterGain.reset (sampleRate, 0.02);
        masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (masterVolumeParam->load(), -60.0f));

        stateFadeStep = (float) (1.0 / juce::jmax (1.0, sampleRate * stateFadeSeconds));
        stateFadeGain = muteRequested.load() ? 0.0f : 1.0f;
        prepared = true;
    }

    void PluginProcessor::releaseResources()
    {
        prepared = false;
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

        lastBlockTime = juce::Time::getMillisecondCounter();

        // Preset or state change: read the mute request first, then the restart flag (the message
        // thread sets them in the opposite order), so a restart is never missed while unmuting.
        const bool mute = muteRequested.load();
        if (restartRequested.exchange (false))
        {
            resetSound();
            stateFadeGain = 0.0f;
            audioMuted = false;
        }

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
        const float fadeTarget = mute ? 0.0f : 1.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            if (stateFadeGain != fadeTarget)
                stateFadeGain = mute ? juce::jmax (0.0f, stateFadeGain - stateFadeStep) : juce::jmin (1.0f, stateFadeGain + stateFadeStep);

            const float g = masterGain.getNextValue() * stateFadeGain;
            for (int ch = 0; ch < numChannels; ++ch)
                buffer.getWritePointer (ch)[i] *= g;
        }

        if (mute && stateFadeGain <= 0.0f)
            audioMuted = true;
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
                restartRequested = true; // fresh voices, faded in
            }
    }
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CrazyDiamondMachine::PluginProcessor();
}
