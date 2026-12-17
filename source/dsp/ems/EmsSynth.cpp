#include "EmsSynth.h"
#include "dsp/Denormals.h"
#include <cmath>

namespace CrazyDiamondMachine::Ems
{
    namespace
    {
        constexpr int controlInterval = 16;

        inline int toInt (float v, int lo, int hi) noexcept { return std::clamp ((int) std::lround (v), lo, hi); }
        inline bool toBool (float v) noexcept { return v >= 0.5f; }
    }

    EmsSynth::EmsSynth() = default;

    void EmsSynth::prepare (double newSampleRate, int)
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        filter.setSampleRate (sampleRate);
        envelope.setSampleRate (sampleRate);
        reverb.prepare (sampleRate); // allocates: prepare only
        noiseLpCoeff = (float) (1.0 - std::exp (-2.0 * 3.14159265358979 * 800.0 / sampleRate));
        reset();
    }

    void EmsSynth::reset()
    {
        envelope.reset();
        filter.reset();
        reverb.reset();
        sequencer.reset();

        osc1Saw.reset (0.0);
        osc2Square.reset (0.0);
        osc2Tri.reset (0.0);
        osc3Square.reset (0.0);
        osc3Tri.reset (0.0);

        stackSize = 0;
        pitchBend = 0.0f;
        seqRunning = seqGateOpen = false;
        currentStep = 0;
        seqCv = 0.0f;
        dest.fill (0.0f);
        controlCounter = 0;
        joyInitialised = false;
    }

    //==============================================================================
    void EmsSynth::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
        // Joystick: a moved parameter (automation / pad) takes over from a MIDI CC. Synced
        // before this block's MIDI, so a CC arriving in the block wins until the next move.
        if (! joyInitialised || params.joyX != lastParamX)
            joyTargetX = std::clamp (params.joyX, -1.0f, 1.0f);
        if (! joyInitialised || params.joyY != lastParamY)
            joyTargetY = std::clamp (params.joyY, -1.0f, 1.0f);
        if (! joyInitialised)
        {
            joyX = joyTargetX;
            joyY = joyTargetY;
        }
        lastParamX = params.joyX;
        lastParamY = params.joyY;
        joyInitialised = true;

        updateSequencerState (numSamples);

        const int numChannels = buffer.getNumChannels();
        int position = 0;

        auto renderTo = [&] (int end)
        {
            for (; position < end; ++position)
            {
                float left = 0.0f, right = 0.0f;
                renderSample (left, right);

                if (numChannels >= 2)
                {
                    buffer.addSample (0, position, left);
                    buffer.addSample (1, position, right);
                }
                else if (numChannels == 1)
                {
                    buffer.addSample (0, position, 0.5f * (left + right));
                }
            }
        };

        for (const auto metadata : midi)
        {
            renderTo (std::clamp (metadata.samplePosition, 0, numSamples));
            handleMidi (metadata.data, metadata.numBytes);
        }

        renderTo (numSamples);
    }

    void EmsSynth::updateSequencerState (int)
    {
        const bool on = toBool (params.seqOn);
        const auto run = (SeqRun) toInt (params.seqRun, 0, 2);
        const int rate = toInt (params.seqRate, 0, 5);

        seqIncrement = StepSequencer::stepsPerSample (transport.bpm, rate, sampleRate);

        bool shouldRun = false;
        switch (run)
        {
            case SeqRun::Free:     shouldRun = on; break;
            case SeqRun::HostPlay: shouldRun = on && transport.isPlaying; break;
            case SeqRun::KeyHeld:  shouldRun = on && stackSize > 0; break;
        }

        if (shouldRun && run == SeqRun::HostPlay && transport.hasPpq)
        {
            // Lock to the song position; the first tick of the block lands exactly on it.
            if (! seqRunning)
                sequencer.reset(); // so the step under the playhead fires on start
            sequencer.setPosition (transport.ppqPosition / StepSequencer::beatsPerStep (rate) - 0.5 * seqIncrement);
        }
        else if (shouldRun && ! seqRunning)
        {
            sequencer.reset(); // start from step 1
        }

        if (! shouldRun && seqRunning && seqGateOpen)
        {
            envelope.release();
            seqGateOpen = false;
        }

        seqRunning = shouldRun;
    }

    void EmsSynth::handleMidi (const juce::uint8* data, int numBytes)
    {
        if (numBytes < 1)
            return;

        const int status = data[0] & 0xF0;
        const bool keyHeldMode = toBool (params.seqOn) && (SeqRun) toInt (params.seqRun, 0, 2) == SeqRun::KeyHeld;

        auto removeNote = [this] (int note)
        {
            for (int i = 0; i < stackSize; ++i)
                if (noteStack[(size_t) i] == note)
                {
                    for (int j = i; j < stackSize - 1; ++j)
                        noteStack[(size_t) j] = noteStack[(size_t) j + 1];
                    --stackSize;
                    return;
                }
        };

        if (status == 0x90 && numBytes >= 3 && data[2] > 0)
        {
            const int note = data[1];
            removeNote (note);
            if (stackSize < (int) noteStack.size())
                noteStack[(size_t) stackSize++] = note;
            lastKey = note;

            if (keyHeldMode && ! seqRunning)
            {
                sequencer.reset();
                seqRunning = true;
            }
            else if (! seqRunning)
            {
                envelope.trigger(); // keyboard plays the envelope when the sequencer isn't
            }
        }
        else if ((status == 0x80 && numBytes >= 2) || (status == 0x90 && numBytes >= 3 && data[2] == 0))
        {
            removeNote (data[1]);

            if (stackSize > 0)
            {
                lastKey = noteStack[(size_t) stackSize - 1]; // legato back to the held key
            }
            else if (keyHeldMode && seqRunning)
            {
                seqRunning = false;
                if (seqGateOpen)
                    envelope.release();
                seqGateOpen = false;
            }
            else if (! seqRunning)
            {
                envelope.release();
            }
        }
        else if (status == 0xB0 && numBytes >= 3)
        {
            const int cc = data[1];
            const float value = (float) data[2] / 127.0f * 2.0f - 1.0f;

            if (cc == 120 || cc == 123)
            {
                stackSize = 0;
                envelope.release();
            }

            const int xcc = toInt (params.joyXcc, 0, 119);
            const int ycc = toInt (params.joyYcc, 0, 119);
            if (xcc > 0 && cc == xcc) joyTargetX = value;
            if (ycc > 0 && cc == ycc) joyTargetY = value;
        }
        else if (status == 0xE0 && numBytes >= 3)
        {
            const int value = (data[2] << 7) | data[1];
            pitchBend = std::clamp ((float) (value - 8192) / 8192.0f, -1.0f, 1.0f);
        }
    }

    //==============================================================================
    void EmsSynth::updateControl()
    {
        const double dt = controlInterval / sampleRate;
        const float driftAmount = std::clamp (params.drift, 0.0f, 1.0f) * 0.25f; // up to +/- 25 cents

        for (size_t i = 0; i < drift.size(); ++i)
            driftSemis[i] = drift[i].advance (dt, rng, 0.3 + 0.1 * (double) i) * driftAmount;

        envelope.setParameters (params.envAttack, params.envOn, params.envDecay, params.envOff, toBool (params.envRepeat));
        reverb.setParameters (params.reverbDecay, params.reverbTone);

        numActivePins = 0;
        for (int s = 0; s < numSources; ++s)
            for (int d = 0; d < numDestinations; ++d)
            {
                const float amount = std::clamp (params.pins[s][d], -1.0f, 1.0f);
                if (amount != 0.0f)
                    activePins[(size_t) numActivePins++] = { s, d, amount };
            }
    }

    void EmsSynth::renderSample (float& outLeft, float& outRight)
    {
        if (controlCounter == 0)
            updateControl();
        controlCounter = (controlCounter + 1) % controlInterval;

        // --- Sequencer -----------------------------------------------------------
        if (seqRunning)
        {
            const int steps = toInt (params.seqSteps, 1, maxSteps);
            const auto tick = sequencer.tick (seqIncrement, steps, std::clamp (params.seqGate, 0.05f, 1.0f));

            if (tick.newStep)
            {
                ++stepTriggers;
                currentStep = tick.step;

                if (toBool (params.stepOn[currentStep]))
                {
                    envelope.trigger();
                    seqGateOpen = true;
                }
                else if (seqGateOpen)
                {
                    envelope.release();
                    seqGateOpen = false;
                }
            }

            if (seqGateOpen && ! tick.gateHigh)
            {
                envelope.release();
                seqGateOpen = false;
            }

            seqCv = Dsp::flushTiny (seqCv + 0.05f * (std::clamp (params.stepFilter[currentStep], 0.0f, 1.0f) - seqCv));
        }

        // --- Pitch ---------------------------------------------------------------
        double notePitch = lastKey;
        if (seqRunning)
            notePitch = 60.0 + params.stepPitch[currentStep]
                      + (toBool (params.seqTranspose) ? (double) (lastKey - 60) : 0.0);
        notePitch += pitchBend * 2.0f;

        auto inc = [this] (double semitones, float octaveMod)
        {
            return 440.0 * std::exp2 ((semitones - 69.0) / 12.0 + std::clamp (octaveMod, -2.0f, 2.0f) * 4.0) / sampleRate;
        };

        const double inc1 = inc (notePitch + params.osc1Tune + params.osc1Fine / 100.0 + driftSemis[0], dest[DstOsc1Pitch]);
        const double inc2 = inc (notePitch + params.osc2Tune + params.osc2Fine / 100.0 + driftSemis[1], dest[DstOsc2Pitch]);
        const double inc3 = toBool (params.osc3KeyTrack)
                              ? inc (notePitch + params.osc3Tune + driftSemis[2], dest[DstOsc3Pitch])
                              : std::max (0.01f, params.osc3Rate) * std::exp2 (std::clamp (dest[DstOsc3Pitch], -2.0f, 2.0f) * 4.0 + driftSemis[2] / 12.0) / sampleRate;

        // --- Sources -------------------------------------------------------------
        using Analog::Wave;
        double unused = -1.0;

        const float saw = osc1Saw.process (inc1, Wave::Saw, 0.5f, -1.0, unused);
        const float sine = std::sin (6.28318530718f * (float) osc1Saw.getPhase());
        const float o1 = sine * params.osc1Sine + saw * params.osc1Saw;

        const float sq2 = osc2Square.process (inc2, Wave::Pulse, params.osc2Shape, -1.0, unused);
        const float tr2 = osc2Tri.process (inc2, Wave::Triangle, 0.5f, -1.0, unused);
        const float o2 = sq2 * params.osc2Square + tr2 * params.osc2Tri;

        const float sq3 = osc3Square.process (inc3, Wave::Pulse, 0.5f, -1.0, unused);
        const float tr3 = osc3Tri.process (inc3, Wave::Triangle, 0.5f, -1.0, unused);
        const float o3 = sq3 * params.osc3Square + tr3 * params.osc3Tri;

        const float white = rng.bipolar();
        noiseLp += noiseLpCoeff * (white - noiseLp);
        const float colour = std::clamp (params.noiseColour, -1.0f, 1.0f);
        const float noise = colour < 0.0f ? white + (2.0f * noiseLp - white) * -colour
                                          : white + ((white - noiseLp) - white) * colour;

        const float env = envelope.next();

        joyX = Dsp::flushTiny (joyX + 0.002f * (joyTargetX - joyX));
        joyY = Dsp::flushTiny (joyY + 0.002f * (joyTargetY - joyY));

        const float sources[numSources] = { o1, o2, o3, noise, env, joyX, joyY, o1 * o2, seqRunning ? seqCv : 0.0f };

        // --- Pin matrix ----------------------------------------------------------
        dest.fill (0.0f);
        for (int i = 0; i < numActivePins; ++i)
        {
            const auto& pin = activePins[(size_t) i];
            dest[(size_t) pin.dst] += sources[pin.src] * pin.amount;
        }

        // --- Filter, VCA, reverb -------------------------------------------------
        const float octaves = dest[DstCutoff] * 5.0f
                            + params.filterKeyTrack * (float) (notePitch - 60.0) / 12.0f
                            + (seqRunning ? params.seqFilterAmt * seqCv : 0.0f);
        filter.setCutoff (params.cutoff * std::exp2 (std::clamp (octaves, -12.0f, 12.0f)));
        filter.setResonance (params.resonance + dest[DstResonance]);
        const float filtered = filter.process (dest[DstFilterIn], white);

        const float envVca = std::clamp (params.envVca, 0.0f, 1.0f);
        const float vca = ((1.0f - envVca) + envVca * env) * std::clamp (1.0f + dest[DstLevel], 0.0f, 2.0f);
        const float dry = (filtered + dest[DstOutput]) * vca * std::clamp (params.level, 0.0f, 1.0f) * 0.5f;

        const float mix = std::clamp (params.reverbMix + 0.5f * dest[DstReverb], 0.0f, 1.0f);
        float wetL = 0.0f, wetR = 0.0f;
        reverb.process (dry, wetL, wetR);

        // Output amplifier saturates softly (bounded to +/-2), like the VCS3's output stage.
        outLeft  = 2.0f * Analog::fastTanh (0.5f * (dry * (1.0f - mix) + wetL * mix));
        outRight = 2.0f * Analog::fastTanh (0.5f * (dry * (1.0f - mix) + wetR * mix));
    }
}
