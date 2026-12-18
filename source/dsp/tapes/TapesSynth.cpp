#include "TapesSynth.h"
#include "dsp/Denormals.h"
#include "dsp/analog/LadderFilter.h" // fastTanh
#include <cmath>

namespace CrazyDiamondMachine::Tapes
{
    namespace
    {
        constexpr int controlInterval = 16;
        constexpr float twoPi = 6.28318530718f;
        constexpr double fadeSeconds = 0.6; // natural fade as the tape runs out

        inline int toInt (float v, int lo, int hi) noexcept { return std::clamp ((int) std::lround (v), lo, hi); }
        inline bool toBool (float v) noexcept { return v >= 0.5f; }

        inline float smoothstep (float x) noexcept
        {
            x = std::clamp (x, 0.0f, 1.0f);
            return x * x * (3.0f - 2.0f * x);
        }
    }

    SvfCoeffs SvfCoeffs::make (float hz, float q, double sampleRate) noexcept
    {
        const double fc = std::clamp ((double) hz, 10.0, 0.45 * sampleRate);
        const auto g = (float) std::tan (3.14159265358979 * fc / sampleRate);
        const float k = 1.0f / std::max (0.1f, q);

        SvfCoeffs c;
        c.a1 = 1.0f / (1.0f + g * (g + k));
        c.a2 = g * c.a1;
        c.a3 = g * c.a2;
        return c;
    }

    float TapesSynth::keyHash (int note, int salt) noexcept
    {
        auto h = (std::uint32_t) note * 2654435761u ^ (std::uint32_t) salt * 40503u;
        h ^= h >> 15;
        h *= 2246822519u;
        h ^= h >> 13;
        return (float) (h & 0xFFFFu) / 32767.5f - 1.0f;
    }

    TapesSynth::TapesSynth()
    {
        std::uint32_t seed = 0x7A9E5u;
        for (auto& v : voices)
        {
            v.rng = Analog::Rng (seed);
            seed = seed * 1664525u + 1013904223u;
        }
    }

    void TapesSynth::prepare (double newSampleRate, int)
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        toneCoeff = (float) (1.0 - std::exp (-2.0 * 3.14159265358979 * 1200.0 / sampleRate));
        hissCoeff = (float) (1.0 - std::exp (-2.0 * 3.14159265358979 * 3000.0 / sampleRate));
        presetIndex = -1; // force formant coefficient refresh
        reset();
    }

    void TapesSynth::reset()
    {
        for (auto& v : voices)
        {
            v.active = v.held = false;
            v.note = -1;
            for (auto& f : v.formant)
                f.reset();
            v.lowpass.reset();
        }
        toneLp = 0.0f;
        controlCounter = 0;
    }

    int TapesSynth::getNumActiveVoices() const noexcept
    {
        int n = 0;
        for (const auto& v : voices)
            if (v.active)
                ++n;
        return n;
    }

    //==============================================================================
    void TapesSynth::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
        const int preset = toInt (params.voice, 0, numVoices - 1);
        if (preset != presetIndex || coeffSampleRate != sampleRate)
        {
            const auto& p = getPreset (preset);
            for (size_t i = 0; i < formantCoeffs.size(); ++i)
                formantCoeffs[i] = SvfCoeffs::make (p.formants[i].freq, p.formants[i].q, sampleRate);
            presetIndex = preset;
            coeffSampleRate = sampleRate;
        }

        int position = 0;
        for (const auto metadata : midi)
        {
            const int eventPos = std::clamp (metadata.samplePosition, 0, numSamples);
            if (eventPos > position)
            {
                renderRange (buffer, position, eventPos);
                position = eventPos;
            }
            handleMidi (metadata.data, metadata.numBytes);
        }

        if (position < numSamples)
            renderRange (buffer, position, numSamples);
    }

    void TapesSynth::handleMidi (const juce::uint8* data, int numBytes)
    {
        if (numBytes < 1)
            return;

        const int status = data[0] & 0xF0;

        if (status == 0x90 && numBytes >= 3 && data[2] > 0)
            noteOn (data[1], (float) data[2] / 127.0f);
        else if ((status == 0x80 && numBytes >= 2) || (status == 0x90 && numBytes >= 3 && data[2] == 0))
            noteOff (data[1]);
        else if (status == 0xB0 && numBytes >= 3 && (data[1] == 120 || data[1] == 123))
            for (auto& v : voices)
                v.held = false;
    }

    void TapesSynth::noteOn (int note, float velocity)
    {
        Voice* target = nullptr;

        for (auto& v : voices)
            if (v.active && v.note == note) { target = &v; break; } // same key: restart its tape

        if (target == nullptr)
            for (auto& v : voices)
                if (! v.active) { target = &v; break; }

        if (target == nullptr)
        {
            target = &voices[0];
            for (auto& v : voices)
                if (v.age < target->age)
                    target = &v;
        }

        auto& v = *target;
        const auto& preset = getPreset (presetIndex);
        const float condition = std::clamp (params.condition, 0.0f, 1.0f);

        v.note = note;
        v.active = v.held = true;
        v.age = ++voiceCounter;
        v.velocityGain = toBool (params.velocity) ? 0.25f + 0.75f * velocity : 1.0f;
        v.tapeTime = v.noteTime = 0.0;
        v.attackPhase = 0.0f;
        v.releaseGain = 1.0f;
        v.tapeDecayGain = 1.0f;
        v.samplePosition = 0.0;

        // Per-key tape condition: the same key always has the same quirks.
        v.tuneCents = condition * 15.0f * keyHash (note, 1);
        v.levelGain = 1.0f - condition * 0.35f * (0.5f + 0.5f * keyHash (note, 2));
        v.wobble = 1.0f + condition * 1.5f * (0.5f + 0.5f * keyHash (note, 3));

        // Wow and flutter: randomised on every key press.
        v.wowRate = 0.4f + 0.8f * v.rng.unipolar();
        v.flutterRate = 6.0f + 6.0f * v.rng.unipolar();
        v.wowPhase = v.rng.unipolar();
        v.flutterPhase = v.rng.unipolar();
        v.vibratoPhase = v.rng.unipolar();

        for (int e = 0; e < 3; ++e)
        {
            const float spread = preset.ensemble > 1 ? ((float) e / (float) (preset.ensemble - 1) - 0.5f) * 2.0f : 0.0f;
            v.detune[(size_t) e] = (spread * preset.detuneCents + v.rng.bipolar() * 2.0f) / 100.0f;
            v.saw[(size_t) e].reset (v.rng.unipolar());
            v.pulse[(size_t) e].reset (v.saw[(size_t) e].getPhase());
        }

        for (auto& f : v.formant)
            f.reset();
        v.lowpass.reset();
    }

    void TapesSynth::noteOff (int note)
    {
        for (auto& v : voices)
            if (v.held && v.note == note)
                v.held = false;
    }

    //==============================================================================
    void TapesSynth::updateVoiceControl (Voice& v, int numSamples, bool useSamples)
    {
        const auto& preset = getPreset (presetIndex);
        const float dt = (float) numSamples / (float) sampleRate;

        v.wowPhase += v.wowRate * dt;           v.wowPhase -= std::floor (v.wowPhase);
        v.flutterPhase += v.flutterRate * dt;   v.flutterPhase -= std::floor (v.flutterPhase);
        v.vibratoPhase += preset.vibratoRate * dt; v.vibratoPhase -= std::floor (v.vibratoPhase);

        const float wowCents = std::clamp (params.wow, 0.0f, 1.0f) * 20.0f * preset.wowBoost * v.wobble
                             * std::sin (twoPi * v.wowPhase);
        const float flutterCents = std::clamp (params.flutter, 0.0f, 1.0f) * preset.flutterBoost * v.wobble
                                 * (6.0f * std::sin (twoPi * v.flutterPhase) + 2.0f * v.flutterJitter.advance (dt, v.rng, 20.0));

        const float speedSemis = std::clamp (params.speed, -1.0f, 1.0f) * 2.0f;
        const double pitchOffset = speedSemis + (v.tuneCents + wowCents + flutterCents) / 100.0;

        if (useSamples)
        {
            const int index = sampleSet->nearest[(size_t) std::clamp (v.note, 0, 127)];
            const auto& s = sampleSet->samples[(size_t) index];
            v.sampleInc = s.sampleRate / sampleRate * std::exp2 ((v.note - s.rootNote + pitchOffset) / 12.0);
            return;
        }

        // Player vibrato fades in after the voice's delay.
        const float vibratoAmount = smoothstep ((float) v.noteTime / std::max (0.01f, preset.vibratoDelay));
        const double vibrato = preset.vibratoCents * vibratoAmount * std::sin (twoPi * v.vibratoPhase) / 100.0;

        const double base = v.note + pitchOffset + vibrato;
        for (int e = 0; e < preset.ensemble; ++e)
            v.inc[(size_t) e] = 440.0 * std::exp2 ((base + v.detune[(size_t) e] - 69.0) / 12.0) / sampleRate;

        // The recording decays slowly over the tape: a control-rate gain is plenty.
        v.tapeDecayGain = std::exp (-(float) v.tapeTime / preset.decaySeconds);

        // Low-pass: key tracked, with a brass-style "blat" at note start, tilted by Tone.
        const float blat = preset.blatOctaves * std::exp (-(float) v.noteTime / std::max (0.01f, preset.blatTime));
        const float octaves = preset.lowpassKeyTrack * (float) (v.note - 60) / 12.0f + blat + params.tone;
        v.lowpassCoeffs = SvfCoeffs::make (preset.lowpassHz * std::exp2 (octaves), 0.7f, sampleRate);
    }

    float TapesSynth::renderVoiceSample (Voice& v, bool useSamples, float& hissOut)
    {
        const auto& preset = getPreset (presetIndex);
        const auto dt = 1.0 / sampleRate;
        const double speedRatio = blockSpeedRatio; // same for every voice: computed once per block

        v.noteTime += dt;
        v.tapeTime += dt * speedRatio;

        // Soft attack
        const float attackTime = (useSamples ? 0.005f : preset.attack) + std::max (0.0f, params.attack);
        v.attackPhase = std::min (1.0f, v.attackPhase + (float) dt / attackTime);
        const float attack = smoothstep (v.attackPhase);

        // Key released: the tape lifts off the head.
        if (! v.held)
            v.releaseGain *= blockReleaseMul;

        // Tape runs out: natural fade over the last part of the 8 seconds.
        float tapeEnd = 1.0f;
        if (toBool (params.tapeLimit))
            tapeEnd = (float) std::clamp ((tapeSeconds - v.tapeTime) / fadeSeconds, 0.0, 1.0);

        const float tapeEnvelope = attack * v.releaseGain * tapeEnd;

        if (v.releaseGain < 1.0e-4f || tapeEnd <= 0.0f)
        {
            v.active = false;
            hissOut = 0.0f;
            return 0.0f;
        }

        // Hiss follows the tape movement, not the recording.
        const float white = v.rng.bipolar();
        v.hissLp += hissCoeff * (white - v.hissLp);
        hissOut = (white - v.hissLp) * tapeEnvelope;

        float out = 0.0f;

        if (useSamples)
        {
            const int index = sampleSet->nearest[(size_t) std::clamp (v.note, 0, 127)];
            const auto& audio = sampleSet->samples[(size_t) index].audio;
            const int length = audio.getNumSamples();
            const auto* data = audio.getReadPointer (0);

            const auto i1 = (int) v.samplePosition;
            if (i1 + 2 >= length)
            {
                v.active = false;
                return 0.0f;
            }

            // 4-point Hermite interpolation
            const float frac = (float) (v.samplePosition - i1);
            const float y0 = data[std::max (0, i1 - 1)], y1 = data[i1], y2 = data[i1 + 1], y3 = data[i1 + 2];
            const float c1 = 0.5f * (y2 - y0);
            const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
            const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            out = ((c3 * frac + c2) * frac + c1) * frac + y1;

            v.samplePosition += v.sampleInc;
        }
        else
        {
            using Analog::Wave;
            double unused = -1.0;
            float source = 0.0f;

            for (int e = 0; e < preset.ensemble; ++e)
            {
                const auto ei = (size_t) e;
                const float saw = v.saw[ei].process (v.inc[ei], Wave::Saw, 0.5f, -1.0, unused);
                const float tri = 1.0f - 4.0f * std::abs ((float) v.saw[ei].getPhase() - 0.5f);
                const float pulse = preset.pulse > 0.0f ? v.pulse[ei].process (v.inc[ei], Wave::Pulse, preset.pulseWidth, -1.0, unused) : 0.0f;
                source += saw * preset.saw + pulse * preset.pulse + tri * preset.tri;
            }

            source = source / (float) preset.ensemble + v.rng.bipolar() * preset.breath;

            float formants = 0.0f, unusedLp = 0.0f;
            if (preset.formantMix > 0.0f)
                for (size_t k = 0; k < v.formant.size(); ++k)
                    formants += v.formant[k].process (formantCoeffs[k], source, unusedLp) * preset.formants[k].gain;

            const float shaped = source * (1.0f - preset.formantMix) + formants * preset.formantMix;
            float lp = 0.0f;
            v.lowpass.process (v.lowpassCoeffs, shaped, lp);

            // The recording itself decays slowly over the length of the tape.
            out = lp * preset.gain * v.tapeDecayGain; // updated at control rate
        }

        return out * tapeEnvelope * v.levelGain * v.velocityGain;
    }

    void TapesSynth::renderRange (juce::AudioBuffer<float>& buffer, int start, int end)
    {
        const bool useSamples = toInt (params.source, 0, 1) == (int) Source::Samples
                             && sampleSet != nullptr && ! sampleSet->samples.empty();

        const int numChannels = buffer.getNumChannels();
        const float saturation = std::clamp (params.saturation, 0.0f, 1.0f);
        const float drive = 1.0f + 3.0f * saturation;
        const float hissLevel = std::clamp (params.hiss, 0.0f, 1.0f) * 0.03f;
        const float tone = std::clamp (params.tone, -1.0f, 1.0f);
        const float level = std::clamp (params.level, 0.0f, 1.0f);

        // Same for every voice: computed once per block instead of per voice per sample.
        blockSpeedRatio = std::exp2 (std::clamp (params.speed, -1.0f, 1.0f) * 2.0 / 12.0);
        blockReleaseMul = (float) std::exp (-4.6 / (std::max (0.02f, params.release) * sampleRate));

        while (start < end)
        {
            const int n = std::min (controlInterval, end - start);

            for (auto& v : voices)
                if (v.active)
                    updateVoiceControl (v, n, useSamples);

            for (int i = 0; i < n; ++i)
            {
                float sum = 0.0f, hiss = 0.0f;

                for (auto& v : voices)
                {
                    if (! v.active)
                        continue;

                    float voiceHiss = 0.0f;
                    sum += renderVoiceSample (v, useSamples, voiceHiss);
                    hiss += voiceHiss;
                }

                float y = sum * 0.35f + hiss * hissLevel;

                // Tape saturation (bounded), then tone tilt.
                y = Analog::fastTanh (drive * y) / drive * (1.0f + saturation);
                toneLp = Dsp::flushTiny (toneLp + toneCoeff * (y - toneLp));
                y = tone < 0.0f ? y + (toneLp - y) * -tone : y + (y - toneLp) * tone;
                y *= level;

                for (int ch = 0; ch < numChannels; ++ch)
                    buffer.addSample (ch, start + i, y);
            }

            start += n;
        }
    }
}
