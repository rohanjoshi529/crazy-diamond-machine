#include "GuitarSynth.h"
#include <cmath>

namespace CrazyDiamondMachine::Guitar
{
    namespace
    {
        constexpr int controlInterval = 16;

        inline int toInt (float v, int lo, int hi) noexcept { return std::clamp ((int) std::lround (v), lo, hi); }
        inline bool toBool (float v) noexcept { return v >= 0.5f; }

        inline float smoothstep (float x) noexcept
        {
            x = std::clamp (x, 0.0f, 1.0f);
            return x * x * (3.0f - 2.0f * x);
        }

        constexpr double echoBeats[] = { 0.0, 1.0, 0.75, 0.5, 1.5, 2.0 }; // Free, 1/4, 1/8 dotted, 1/8, 1/4 dotted, 1/2
        constexpr float bloomMultipliers[] = { 1.0f, 2.0f, 3.0f };         // fundamental, octave, octave + fifth
    }

    float GuitarSynth::pickupPosition (int pickupIndex) noexcept
    {
        // Strat-style positions as a fraction of the 25.5" scale, measured from the bridge saddle.
        switch (pickupIndex)
        {
            case 0:  return 0.065f; // bridge
            case 1:  return 0.155f; // middle
            case 2:
            default: return 0.25f;  // neck
        }
    }

    GuitarSynth::GuitarSynth() = default;

    void GuitarSynth::prepare (double newSampleRate, int)
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;

        string.prepare (sampleRate);
        dcBlock.prepare (sampleRate);
        compressor.prepare (sampleRate);
        drive.prepare (sampleRate);
        amp.prepare (sampleRate);
        cabinet.prepare (sampleRate);
        echo.prepare (sampleRate);
        reverb.prepare (sampleRate);

        bodyLow.set (Biquad::Type::BandPass, 98.0, 3.0, 0.0, sampleRate);
        bodyHigh.set (Biquad::Type::BandPass, 215.0, 4.0, 0.0, sampleRate);
        bendCoeff = (float) (1.0 - std::exp (-1.0 / (0.004 * sampleRate)));

        reset();
    }

    void GuitarSynth::reset()
    {
        string.reset();
        for (auto* f : { &pickupResonance, &bodyLow, &bodyHigh, &feedbackBand })
            f->reset();
        echo.reset();
        stackSize = 0;
        held = false;
        holdSeconds = 0.0;
        lastAmpOut = lastString = 0.0f;
        bend = bendSmoothed = 0.0f;
        wheel = aftertouch = 0.0f;
        controlCounter = 0;
    }

    double GuitarSynth::bendSemitones() const noexcept
    {
        return std::clamp ((double) params.bendRange, 2.0, 12.0);
    }

    //==============================================================================
    void GuitarSynth::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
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

    void GuitarSynth::handleMidi (const juce::uint8* data, int numBytes)
    {
        if (numBytes < 1)
            return;

        const int status = data[0] & 0xF0;

        if (status == 0x90 && numBytes >= 3 && data[2] > 0)
            noteOn (data[1], (float) data[2] / 127.0f);
        else if ((status == 0x80 && numBytes >= 2) || (status == 0x90 && numBytes >= 3 && data[2] == 0))
            noteOff (data[1]);
        else if (status == 0xE0 && numBytes >= 3)
            bend = (float) (((data[2] << 7) | data[1]) - 8192) / 8192.0f;
        else if (status == 0xD0 && numBytes >= 2)
            aftertouch = (float) data[1] / 127.0f;
        else if (status == 0xA0 && numBytes >= 3 && stackSize > 0 && data[1] == stack[(size_t) stackSize - 1])
            aftertouch = (float) data[2] / 127.0f;
        else if (status == 0xB0 && numBytes >= 3)
        {
            if (data[1] == 1)
                wheel = (float) data[2] / 127.0f;
            else if (data[1] == 120 || data[1] == 123)
            {
                stackSize = 0;
                held = false;
            }
        }
    }

    void GuitarSynth::noteOn (int note, float velocity)
    {
        const bool legatoSlide = stackSize > 0 && toInt (params.pickMode, 0, 1) == (int) PickMode::Legato;

        // Move the note to the top of the stack.
        for (int i = 0; i < stackSize; ++i)
            if (stack[(size_t) i] == note)
            {
                for (int j = i; j < stackSize - 1; ++j)
                    stack[(size_t) j] = stack[(size_t) j + 1];
                --stackSize;
                break;
            }
        if (stackSize == (int) stack.size())
        {
            for (int j = 0; j < stackSize - 1; ++j)
                stack[(size_t) j] = stack[(size_t) j + 1];
            --stackSize;
        }
        stack[(size_t) stackSize++] = note;

        targetPitch = note;

        if (legatoSlide)
            return; // slide to the new fret: no pick, the string keeps ringing

        // Picked note: jump to the fret and pick. Picking a ringing string re-excites it, like a real one.
        currentPitch = note;

        held = true;
        holdSeconds = 0.0;
        lastVelocity = velocity;
        string.setFrequency (440.0 * std::exp2 ((currentPitch + bendSmoothed * bendSemitones() - 69.0) / 12.0));
        updateControl(); // string decay and filters for the new note before exciting it
        string.pluck (0.35f + 0.65f * velocity,
                      std::clamp (params.pickBrightness + 0.3f * (velocity - 0.6f), 0.0f, 1.0f),
                      params.pickPosition, rng);
        ++pluckCount;
    }

    void GuitarSynth::noteOff (int note)
    {
        for (int i = 0; i < stackSize; ++i)
            if (stack[(size_t) i] == note)
            {
                for (int j = i; j < stackSize - 1; ++j)
                    stack[(size_t) j] = stack[(size_t) j + 1];
                --stackSize;
                break;
            }

        if (stackSize > 0)
            targetPitch = stack[(size_t) stackSize - 1]; // pull-off / slide back, no pick
        else
            held = false;                                 // fretting hand lets go: the string is muted
    }

    //==============================================================================
    void GuitarSynth::updateControl()
    {
        const double glide = std::max (0.001, (double) params.glide);
        glideCoeff = 1.0 - std::exp (-1.0 / (glide / 3.0 * sampleRate));

        // Released: the fretting hand mutes the string quickly.
        const double sustainSeconds = held ? (double) params.sustain : 0.12;
        string.setDecay (sustainSeconds, held ? params.damping : std::max (0.5f, params.damping));

        const int pickup = toInt (params.pickup, 0, 4);
        const double resonanceHz = pickup == 2 || pickup == 4 ? 3600.0 : 4300.0; // neck pickups sound darker
        pickupResonance.set (Biquad::Type::LowPass, resonanceHz, 1.8, 0.0, sampleRate);

        compressor.setAmount (params.compressor);
        drive.set ((Drive::Type) toInt (params.driveType, 0, 1), params.drive, params.driveTone);
        amp.set (params.ampGain, params.bass, params.middle, params.treble, params.presence, params.master);

        const int sync = toInt (params.echoSync, 0, 5);
        const double bpm = transport.bpm > 1.0 ? transport.bpm : 120.0;
        const double echoSeconds = sync == 0 ? (double) params.echoTime : echoBeats[sync] * 60.0 / bpm;
        echo.set (echoSeconds, params.echoFeedback, params.echoWow, params.echoTone);
        reverb.setSize (params.reverbSize);

        const double freq = 440.0 * std::exp2 ((currentPitch - 69.0) / 12.0);
        const float harmonic = bloomMultipliers[toInt (params.bloomHarmonic, 0, 2)];
        feedbackBand.set (Biquad::Type::BandPass, freq * harmonic, 6.0, 0.0, sampleRate);
    }

    void GuitarSynth::renderRange (juce::AudioBuffer<float>& buffer, int start, int end)
    {
        const int numChannels = buffer.getNumChannels();
        const int pickup = toInt (params.pickup, 0, 4);
        const float level = std::clamp (params.level, 0.0f, 1.0f);
        const float echoMix = std::clamp (params.echoMix, 0.0f, 1.0f);
        const float reverbMix = std::clamp (params.reverbMix, 0.0f, 1.0f);
        const float body = std::clamp (params.body, 0.0f, 1.0f);
        const bool cabOn = toBool (params.cabinet);
        const double dt = 1.0 / sampleRate;

        const float vibAmount = std::clamp (wheel * params.wheelVibrato + aftertouch * params.aftertouchVibrato, 0.0f, 1.0f);
        const double vibDepth = std::clamp ((double) params.vibratoDepth, 0.0, 100.0) / 100.0 * vibAmount;

        for (int i = start; i < end; ++i)
        {
            if (controlCounter <= 0)
            {
                updateControl();
                controlCounter = controlInterval;
            }
            --controlCounter;

            // Pitch: glide (slides), bend, upward finger vibrato with a little human drift.
            currentPitch += (targetPitch - currentPitch) * glideCoeff;
            bendSmoothed += bendCoeff * (bend - bendSmoothed);

            const double rate = std::clamp ((double) params.vibratoRate, 2.0, 9.0)
                              * (1.0 + 0.08 * vibratoDrift.advance (dt, rng, 2.0));
            vibratoPhase += rate * dt;
            vibratoPhase -= std::floor (vibratoPhase);
            lastVibrato = vibDepth * (0.5 - 0.5 * std::cos (6.283185307179586 * vibratoPhase));

            const double pitch = currentPitch + bendSmoothed * bendSemitones() + lastVibrato;
            string.setFrequency (440.0 * std::exp2 ((pitch - 69.0) / 12.0));

            // Feedback bloom: after holding for Bloom Time the string is driven at the chosen
            // harmonic by its own band-passed motion, standing in for the amp-to-string acoustic
            // loop. Driving from the string itself keeps the loop phase right at any pickup or
            // amp setting; the string's soft limiter sets the final level.
            float feedbackIn = 0.0f;
            if (held)
            {
                holdSeconds += dt;
                const float onset = std::max (0.1f, params.bloomTime);
                const float b = smoothstep ((float) ((holdSeconds - onset) / onset)) * std::clamp (params.bloom, 0.0f, 1.0f);
                if (b > 0.0f)
                    feedbackIn = (float) (0.25 * b / string.getPeriod()) * feedbackBand.process (lastString);
            }

            lastString = string.process (feedbackIn);

            // Pickups (single coils; the 2-pickup positions sum two comb taps).
            float pick;
            switch (pickup)
            {
                case 3:  pick = 0.5f * (string.pickupOutput (pickupPosition (0)) + string.pickupOutput (pickupPosition (1))); break;
                case 4:  pick = 0.5f * (string.pickupOutput (pickupPosition (2)) + string.pickupOutput (pickupPosition (1))); break;
                default: pick = string.pickupOutput (pickupPosition (pickup)); break;
            }

            float x = pickupResonance.process (pick * 0.6f);
            x += body * (bodyLow.process (x) + 0.6f * bodyHigh.process (x));
            x = dcBlock.process (x);

            // Pedalboard and amp
            x = compressor.process (x);
            x = drive.process (x);
            x = amp.process (x);
            lastAmpOut = x;
            if (cabOn)
                x = cabinet.process (x) * 1.4f;

            // Tape echo, then reverb
            const float wet = echo.process (x);
            const float y = x + echoMix * wet;

            float revL = 0.0f, revR = 0.0f;
            reverb.process (y, revL, revR);

            const float left = 2.0f * Analog::fastTanh (0.5f * level * (y + reverbMix * revL));
            const float right = 2.0f * Analog::fastTanh (0.5f * level * (y + reverbMix * revR));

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
