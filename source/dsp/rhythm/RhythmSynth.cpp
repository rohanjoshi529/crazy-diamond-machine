#include "RhythmSynth.h"
#include <cmath>

namespace CrazyDiamondMachine::Rhythm
{
    namespace
    {
        inline int toInt (float v, int lo, int hi) noexcept { return std::clamp ((int) std::lround (v), lo, hi); }
        constexpr double echoBeats[] = { 0.25, 0.5, 0.75, 1.0 }; // 1/16, 1/8, 1/8 dotted, 1/4
    }

    int RhythmSynth::voiceForNote (int note) noexcept
    {
        switch (note)
        {
            case 35: case 36:          return Kick;
            case 37:                   return Rim;
            case 38: case 40:          return Snare;
            case 42: case 44: case 46: return HiHat;
            case 54:                   return Tambourine;
            case 56:                   return Cowbell;
            case 62: case 63: case 64: return Conga;
            case 73: case 74:          return Guiro;
            default:                   return -1;
        }
    }

    void RhythmSynth::prepare (double newSampleRate, int)
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        kit.prepare (sampleRate);
        gated.prepare (sampleRate);
        echo.prepare (sampleRate);
        reset();
    }

    void RhythmSynth::reset()
    {
        kit.reset();
        gated.reset();
        echo.reset();
        running = false;
        lastMode = PlayMode::Off;
        hostWasPlaying = false;
        position = 0.0;
        nextStep = 0;
    }

    double RhythmSynth::stepTime (long long step) const noexcept
    {
        // Swing delays every off-beat 16th by up to 3/8 of a step.
        const double swing = std::clamp ((double) params.swing, 0.0, 0.75) * 0.5;
        return (double) step + ((step & 1) != 0 ? swing : 0.0);
    }

    void RhythmSynth::trigger (int voice, float velocity)
    {
        if (voice < 0 || voice >= numVoices)
            return;
        kit.trigger (voice, velocity);
        ++triggers[(size_t) voice];
    }

    void RhythmSynth::fireStep (long long step)
    {
        const int length = toInt (params.length, 1, numSteps);
        const auto s = (int) (((step % length) + length) % length);
        const int pattern = toInt (params.pattern, 0, 4);

        for (int v = 0; v < numVoices; ++v)
        {
            const float velocity = pattern == UserPattern
                                     ? (params.user[(size_t) v][(size_t) s] >= 0.5f ? 0.8f : 0.0f)
                                     : presetStepVelocity (pattern, v, s);
            if (velocity > 0.0f)
                trigger (v, velocity);
        }
        ++stepsFired;
    }

    void RhythmSynth::startBlock (int numSamples)
    {
        for (int v = 0; v < numVoices; ++v)
            kit.setVoice (v, { params.voiceLevel[(size_t) v], params.voiceTune[(size_t) v], params.voiceDecay[(size_t) v] });

        const auto mode = (PlayMode) toInt (params.playMode, 0, 2);
        const double hostBpm = transport.bpm > 1.0 ? transport.bpm : 120.0;
        double bpm = hostBpm;

        switch (mode)
        {
            case PlayMode::Free:
                bpm = std::clamp ((double) params.tempo, 30.0, 300.0);
                if (lastMode != PlayMode::Free || ! running)
                {
                    position = 0.0;  // start from the top of the pattern
                    nextStep = 0;
                }
                running = true;
                break;

            case PlayMode::HostSync:
                if (transport.isPlaying && transport.hasPpq)
                {
                    const double hostPosition = transport.ppqPosition * 4.0;
                    // Started, or the host jumped (loop, scrub): resync to the next step.
                    if (! hostWasPlaying || lastMode != PlayMode::HostSync || std::abs (hostPosition - position) > 0.5)
                        nextStep = (long long) std::ceil (hostPosition - 1.0e-9);
                    position = hostPosition;
                    running = true;
                }
                else
                {
                    running = false;
                }
                break;

            case PlayMode::Off:
            default:
                running = false;
                break;
        }

        hostWasPlaying = transport.isPlaying;
        lastMode = mode;
        increment = bpm / 60.0 * 4.0 / sampleRate;

        gated.update (params.gatedSize, params.gatedHold, params.gatedRelease, -40.0f);
        const double spacing = echoBeats[toInt (params.echoSync, 0, 3)] * 60.0 / bpm;
        echo.update (0, spacing, std::clamp (params.echoFeedback / 0.9f, 0.0f, 1.0f), -0.2f, 0.2f);
        juce::ignoreUnused (numSamples);
    }

    void RhythmSynth::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
        startBlock (numSamples);

        const int numChannels = buffer.getNumChannels();
        const float level = std::clamp (params.level, 0.0f, 1.0f);
        const float gatedSend = std::clamp (params.gatedSend, 0.0f, 1.0f);
        const float echoSend = std::clamp (params.echoSend, 0.0f, 1.0f);

        auto midiIt = midi.begin();

        for (int i = 0; i < numSamples; ++i)
        {
            // Sample-accurate MIDI
            while (midiIt != midi.end() && (*midiIt).samplePosition <= i)
            {
                const auto m = *midiIt;
                if (m.numBytes >= 3 && (m.data[0] & 0xF0) == 0x90 && m.data[2] > 0)
                    trigger (voiceForNote (m.data[1]), (float) m.data[2] / 127.0f);
                ++midiIt;
            }

            if (running)
            {
                while (position >= stepTime (nextStep))
                    fireStep (nextStep++);
                position += increment;
            }

            float l = 0.0f, r = 0.0f;
            kit.process (l, r);

            float gl = 0.0f, gr = 0.0f;
            if (gatedSend > 0.0f)
                gated.process (l * gatedSend, r * gatedSend, gl, gr);

            float el = 0.0f, er = 0.0f;
            if (echoSend > 0.0f)
                echo.process ((l + gl) * echoSend, (r + gr) * echoSend, el, er);

            const float left = 2.0f * Analog::fastTanh (0.5f * level * (l + gl + el));
            const float right = 2.0f * Analog::fastTanh (0.5f * level * (r + gr + er));

            if (numChannels >= 2)
            {
                buffer.addSample (0, i, left);
                buffer.addSample (1, i, right);
                for (int ch = 2; ch < numChannels; ++ch)
                    buffer.addSample (ch, i, 0.5f * (left + right));
            }
            else if (numChannels == 1)
            {
                buffer.addSample (0, i, 0.5f * (left + right));
            }
        }
    }
}
