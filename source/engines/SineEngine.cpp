#include "SineEngine.h"
#include <cmath>

namespace CrazyDiamondMachine
{
    SineEngine::SineEngine() = default;

    void SineEngine::prepare (double newSampleRate, int)
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;

        for (auto& v : voices)
        {
            v.envelope.setSampleRate (sampleRate);
            v.envelope.setParameters ({ 0.005f, 0.15f, 0.8f, 0.3f });
        }

        reset();
    }

    void SineEngine::reset()
    {
        for (auto& v : voices)
        {
            v.envelope.reset();
            v.note = -1;
            v.held = false;
            v.phase = 0.0;
        }
    }

    void SineEngine::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
        int position = 0;

        for (const auto metadata : midi)
        {
            const int eventPos = juce::jlimit (0, numSamples, metadata.samplePosition);

            if (eventPos > position)
            {
                renderVoices (buffer, position, eventPos - position);
                position = eventPos;
            }

            handleMidiEvent (metadata.data, metadata.numBytes);
        }

        if (position < numSamples)
            renderVoices (buffer, position, numSamples - position);
    }

    void SineEngine::handleMidiEvent (const juce::uint8* data, int numBytes)
    {
        if (numBytes < 1)
            return;

        const int status = data[0] & 0xF0;

        if (status == 0x90 && numBytes >= 3)
        {
            if (data[2] > 0)
                noteOn (data[1], (float) data[2] / 127.0f);
            else
                noteOff (data[1]);
        }
        else if (status == 0x80 && numBytes >= 2)
        {
            noteOff (data[1]);
        }
        else if (status == 0xB0 && numBytes >= 3 && (data[1] == 120 || data[1] == 123))
        {
            // All sound off / all notes off
            for (auto& v : voices)
            {
                v.held = false;
                v.envelope.noteOff();
            }
        }
    }

    void SineEngine::noteOn (int note, float velocity)
    {
        Voice* target = nullptr;

        // Prefer a free voice, otherwise steal the oldest one.
        for (auto& v : voices)
            if (! v.isActive()) { target = &v; break; }

        if (target == nullptr)
        {
            target = &voices[0];
            for (auto& v : voices)
                if (v.age < target->age)
                    target = &v;
        }

        target->note = note;
        target->held = true;
        target->age = ++voiceCounter;
        target->level = 0.2f * velocity;
        target->phase = 0.0;
        target->phaseDelta = juce::MathConstants<double>::twoPi
                             * juce::MidiMessage::getMidiNoteInHertz (note) / sampleRate;
        target->envelope.reset();
        target->envelope.noteOn();
    }

    void SineEngine::noteOff (int note)
    {
        for (auto& v : voices)
        {
            if (v.held && v.note == note)
            {
                v.held = false;
                v.envelope.noteOff();
            }
        }
    }

    void SineEngine::renderVoices (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
    {
        const int numChannels = buffer.getNumChannels();

        for (auto& v : voices)
        {
            if (! v.isActive())
                continue;

            for (int i = 0; i < numSamples; ++i)
            {
                const float sample = (float) std::sin (v.phase) * v.level * v.envelope.getNextSample();

                v.phase += v.phaseDelta;
                if (v.phase >= juce::MathConstants<double>::twoPi)
                    v.phase -= juce::MathConstants<double>::twoPi;

                for (int ch = 0; ch < numChannels; ++ch)
                    buffer.addSample (ch, startSample + i, sample);

                if (! v.isActive())
                {
                    v.note = -1;
                    break;
                }
            }
        }
    }
}
