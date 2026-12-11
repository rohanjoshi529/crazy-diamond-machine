#include "AnalogSynth.h"
#include <cmath>

namespace CrazyDiamondMachine::Analog
{
    namespace
    {
        constexpr int controlInterval = 8; // samples between modulation/coefficient updates

        inline double noteToInc (double semitones, double sampleRate) noexcept
        {
            return 440.0 * std::exp2 ((semitones - 69.0) / 12.0) / sampleRate;
        }

        inline int toInt (float v, int lo, int hi) noexcept
        {
            return std::clamp ((int) std::lround (v), lo, hi);
        }

        inline bool toBool (float v) noexcept { return v >= 0.5f; }

        inline Wave toWave (float v) noexcept { return (Wave) toInt (v, 0, 2); }
    }

    AnalogSynth::AnalogSynth()
    {
        std::uint32_t seed = 0x9E3779B9u;
        for (auto& v : voices)
        {
            v.rng = Rng (seed);
            seed = seed * 1664525u + 1013904223u;
        }
    }

    void AnalogSynth::prepare (double newSampleRate, int)
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;

        for (auto& v : voices)
        {
            v.filter.setSampleRate (sampleRate);
            v.ampEnv.setSampleRate (sampleRate);
            v.filterEnv.setSampleRate (sampleRate);
        }

        reset();
    }

    void AnalogSynth::reset()
    {
        silenceAll();
        modWheel = aftertouch = pitchBend = 0.0f;
        lfo1.reset();
        lfo2.reset();
    }

    void AnalogSynth::silenceAll()
    {
        for (auto& v : voices)
        {
            v.ampEnv.reset();
            v.filterEnv.reset();
            v.filter.reset();
            v.held = false;
            v.note = -1;
            v.startDelay = 0;

            // Free-running analog oscillators: start each at a random phase.
            for (auto& o : v.osc)
                o.reset (v.rng.unipolar());
        }

        stackSize = 0;
    }

    int AnalogSynth::getNumActiveVoices() const noexcept
    {
        int n = 0;
        for (const auto& v : voices)
            if (v.isActive())
                ++n;
        return n;
    }

    bool AnalogSynth::isMonoMode() const noexcept
    {
        return (Model) currentModel != Model::Prophet || currentUnison;
    }

    int AnalogSynth::getPolyVoiceCount() const noexcept
    {
        return toInt (params.voices, 5, maxVoices);
    }

    //==============================================================================
    void AnalogSynth::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
    {
        const int model = toInt (params.model, 0, 2);
        const bool unison = toBool (params.unison);

        if (model != currentModel || unison != currentUnison)
        {
            silenceAll();
            currentModel = model;
            currentUnison = unison;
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

    void AnalogSynth::renderRange (juce::AudioBuffer<float>& buffer, int start, int end)
    {
        while (start < end)
        {
            const int n = std::min (controlInterval, end - start);
            updateGlobals (n);

            for (auto& v : voices)
                if (v.isActive())
                    renderVoice (v, buffer, start, n);

            start += n;
        }
    }

    //==============================================================================
    void AnalogSynth::handleMidi (const juce::uint8* data, int numBytes)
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
        else if (status == 0xB0 && numBytes >= 3)
        {
            if (data[1] == 1)
                modWheel = (float) data[2] / 127.0f;
            else if (data[1] == 120 || data[1] == 123)
                allNotesOff();
        }
        else if (status == 0xD0 && numBytes >= 2)
        {
            aftertouch = (float) data[1] / 127.0f;
        }
        else if (status == 0xA0 && numBytes >= 3)
        {
            aftertouch = (float) data[2] / 127.0f; // poly pressure treated as channel pressure
        }
        else if (status == 0xE0 && numBytes >= 3)
        {
            const int value = (data[2] << 7) | data[1];
            pitchBend = std::clamp ((float) (value - 8192) / 8192.0f, -1.0f, 1.0f);
        }
    }

    void AnalogSynth::startVoice (Voice& v, int note, float velocity, bool retrigger)
    {
        const bool wasActive = v.isActive();

        if (v.note < 0 || params.glide < 0.001f)
            v.pitch = note;

        v.note = note;
        v.targetPitch = note;
        v.held = true;

        if (! retrigger)
            return;

        const float slop = std::clamp (params.slop, 0.0f, 1.0f);
        v.velocity = velocity;
        v.age = ++voiceCounter;
        v.slopDetune = v.rng.bipolar() * slop * 6.0f;
        v.envTimeScale = 1.0f + v.rng.bipolar() * slop * 0.1f;

        // Timing slop only on fresh voices, so retriggers never get a gap.
        v.startDelay = wasActive ? 0 : (int) (v.rng.unipolar() * slop * 0.003 * sampleRate);

        v.ampEnv.noteOn();
        v.filterEnv.noteOn();
    }

    void AnalogSynth::noteOn (int note, float velocity)
    {
        if (currentModel < 0)
            return;

        if (isMonoMode())
        {
            const bool wasHeld = stackSize > 0;

            // Move the note to the top of the stack.
            for (int i = 0; i < stackSize; ++i)
                if (noteStack[(size_t) i] == note)
                {
                    for (int j = i; j < stackSize - 1; ++j)
                        noteStack[(size_t) j] = noteStack[(size_t) j + 1];
                    --stackSize;
                    break;
                }

            if (stackSize < (int) noteStack.size())
                noteStack[(size_t) stackSize++] = note;

            const bool retrigger = ! (toBool (params.legato) && wasHeld);
            const int count = currentUnison ? getPolyVoiceCount() : 1;
            const float detune = std::clamp (params.unisonDetune, 0.0f, 1.0f) * 0.25f; // up to +/- 25 cents

            for (int i = 0; i < count; ++i)
            {
                auto& v = voices[(size_t) i];
                v.unisonOffset = count > 1 ? ((float) i / (float) (count - 1) - 0.5f) * 2.0f * detune : 0.0f;
                startVoice (v, note, velocity, retrigger);
            }

            return;
        }

        // Poly (PROPHET)
        const int polyCount = getPolyVoiceCount();
        Voice* target = nullptr;

        for (auto& v : voices)
            if (v.note == note && v.isActive()) { target = &v; break; }

        if (target == nullptr)
            for (int i = 0; i < polyCount; ++i)
                if (! voices[(size_t) i].isActive()) { target = &voices[(size_t) i]; break; }

        if (target == nullptr)
        {
            // Steal: prefer the oldest released voice, otherwise the oldest voice.
            for (int pass = 0; pass < 2 && target == nullptr; ++pass)
                for (int i = 0; i < polyCount; ++i)
                {
                    auto& v = voices[(size_t) i];
                    if (pass == 0 && v.held)
                        continue;
                    if (target == nullptr || v.age < target->age)
                        target = &v;
                }
        }

        target->unisonOffset = 0.0f;
        startVoice (*target, note, velocity, true);
    }

    void AnalogSynth::noteOff (int note)
    {
        if (currentModel < 0)
            return;

        if (isMonoMode())
        {
            for (int i = 0; i < stackSize; ++i)
                if (noteStack[(size_t) i] == note)
                {
                    for (int j = i; j < stackSize - 1; ++j)
                        noteStack[(size_t) j] = noteStack[(size_t) j + 1];
                    --stackSize;
                    break;
                }

            const int count = currentUnison ? getPolyVoiceCount() : 1;

            if (stackSize > 0)
            {
                // Return to the previous held note (single trigger when legato).
                const int top = noteStack[(size_t) stackSize - 1];
                const bool retrigger = ! toBool (params.legato);
                for (int i = 0; i < count; ++i)
                    startVoice (voices[(size_t) i], top, voices[(size_t) i].velocity, retrigger);
            }
            else
            {
                for (auto& v : voices)
                {
                    v.held = false;
                    v.ampEnv.noteOff();
                    v.filterEnv.noteOff();
                }
            }

            return;
        }

        for (auto& v : voices)
            if (v.held && v.note == note)
            {
                v.held = false;
                v.ampEnv.noteOff();
                v.filterEnv.noteOff();
            }
    }

    void AnalogSynth::allNotesOff()
    {
        stackSize = 0;
        for (auto& v : voices)
        {
            v.held = false;
            v.ampEnv.noteOff();
            v.filterEnv.noteOff();
        }
    }

    //==============================================================================
    void AnalogSynth::updateGlobals (int numSamples)
    {
        const double dt = numSamples / sampleRate;
        const auto model = (Model) currentModel;

        const float lfo1Value = lfo1.advance (params.lfo1Rate * dt, (LfoShape) toInt (params.lfo1Shape, 0, 4), rng);
        const float lfo2Value = lfo2.advance (params.lfo2Rate * dt, (LfoShape) toInt (params.lfo2Shape, 0, 4), rng);

        const float wheelGate = std::clamp (params.wheelLfo, 0.0f, 1.0f);
        const float wheelScale = (1.0f - wheelGate) + wheelGate * modWheel;

        const bool soloist = model == Model::Arp && toBool (params.arpSoloist);
        const float atVibrato = soloist ? std::max (params.atVibrato, 0.5f) : params.atVibrato;
        const float atCutoff  = soloist ? std::max (params.atCutoff, 3.0f) : params.atCutoff;

        globalPitch = pitchBend * (float) toInt (params.bendRange, 2, 12)
                    + lfo1Value * params.lfo1Pitch * wheelScale
                    + lfo2Value * params.lfo2Pitch
                    + lfo1Value * atVibrato * aftertouch;

        globalCutoff = lfo1Value * params.lfo1Cutoff * wheelScale
                     + lfo2Value * params.lfo2Cutoff
                     + params.wheelCutoff * modWheel
                     + atCutoff * aftertouch;

        ampMod = 1.0f - std::clamp (params.lfo2Amp, 0.0f, 1.0f) * 0.5f * (1.0f + lfo2Value);
        pwMod = lfo1Value * std::clamp (params.pwmAmount, 0.0f, 1.0f) * 0.45f;

        const float level = std::clamp (params.level, 0.0f, 1.0f);
        if (model != Model::Prophet)
            voiceGain = 0.6f * level;
        else if (currentUnison)
            voiceGain = 0.6f * level / std::sqrt ((float) getPolyVoiceCount());
        else
            voiceGain = 0.35f * level;
    }

    void AnalogSynth::updateVoiceControl (Voice& v, int numSamples)
    {
        const double dt = numSamples / sampleRate;
        const auto model = (Model) currentModel;
        const float age = std::clamp (params.age, 0.0f, 1.0f);
        const float slop = std::clamp (params.slop, 0.0f, 1.0f);

        // Glide (exponential, like an RC lag on the keyboard CV)
        if (params.glide >= 0.001f)
            v.pitch += (v.targetPitch - v.pitch) * (1.0 - std::exp (-3.0 * dt / params.glide));
        else
            v.pitch = v.targetPitch;

        float drift[4];
        for (int i = 0; i < 4; ++i)
            drift[i] = v.drift[(size_t) i].advance (dt, v.rng, 0.4 + 0.07 * i);

        const float slopWander = v.slopDrift.advance (dt, v.rng, 0.15);

        const double base = v.pitch + globalPitch + v.unisonOffset
                          + (v.slopDetune + slopWander * slop * 4.0f) / 100.0;

        v.inc[0] = noteToInc (base + drift[0] * age * 0.15, sampleRate);
        v.inc[1] = noteToInc (base + params.osc2Semi + params.osc2Fine / 100.0 + drift[1] * age * 0.15, sampleRate);
        v.inc[2] = noteToInc (base + params.osc3Semi + params.osc3Fine / 100.0 + drift[2] * age * 0.15, sampleRate);

        // Filter
        const float octaves = params.keyTrack * (float) (v.pitch - 60.0) / 12.0f
                            + params.filterEnvAmount * 7.0f * v.filterEnv.getValue()
                            + globalCutoff
                            + params.velCutoff * v.velocity
                            + drift[3] * age * 0.3f;

        v.filter.setType ((FilterType) (int) model);
        v.filter.setResonance (params.resonance);
        v.filter.setDrive (params.drive);
        v.filter.setCutoff (params.cutoff * std::exp2 (std::clamp (octaves, -12.0f, 12.0f)));
        v.baseG = v.filter.getG();

        v.pulseWidth = params.pulseWidth + pwMod;
        v.ampGain = (1.0f - params.velAmp) + params.velAmp * v.velocity;

        // Envelope character per model
        float curvature = 4.0f, overshoot = 1.25f, timeScale = v.envTimeScale;
        float ampRelease = params.aRelease, filterRelease = params.fRelease;

        switch (model)
        {
            case Model::Mini:
                curvature = 4.0f; overshoot = 1.25f;
                if (toBool (params.miniDecayRelease))
                {
                    ampRelease = params.aDecay;
                    filterRelease = params.fDecay;
                }
                else
                {
                    ampRelease = filterRelease = 0.01f;
                }
                break;

            case Model::Arp:
                curvature = 6.5f; overshoot = 1.03f; timeScale *= 0.8f; // snappier, near-linear attack
                break;

            case Model::Prophet:
            default:
                curvature = 4.5f; overshoot = 1.2f;
                break;
        }

        v.ampEnv.setParameters (params.aAttack * timeScale, params.aDecay * timeScale, params.aSustain,
                                ampRelease * timeScale, curvature, overshoot);
        v.filterEnv.setParameters (params.fAttack * timeScale, params.fDecay * timeScale, params.fSustain,
                                   filterRelease * timeScale, curvature, overshoot);
    }

    void AnalogSynth::renderVoice (Voice& v, juce::AudioBuffer<float>& buffer, int start, int numSamples)
    {
        updateVoiceControl (v, numSamples);

        const auto model = (Model) currentModel;
        const int numChannels = buffer.getNumChannels();
        const bool sync = toBool (params.sync);
        const Wave w1 = toWave (params.osc1Wave), w2 = toWave (params.osc2Wave), w3 = toWave (params.osc3Wave);
        const float l1 = params.osc1Level, l2 = params.osc2Level, l3 = params.osc3Level, ln = params.noiseLevel;

        const bool pmFreq = toBool (params.pmToFreq), pmPW = toBool (params.pmToPW), pmFilter = toBool (params.pmToFilter);
        const float pmEnvAmt = std::clamp (params.pmFilterEnv, 0.0f, 1.0f);
        const float pmOscAmt = std::clamp (params.pmOscB, 0.0f, 1.0f);
        const bool polyModOn = model == Model::Prophet && (pmEnvAmt > 0.0f || pmOscAmt > 0.0f);

        for (int i = 0; i < numSamples; ++i)
        {
            if (v.startDelay > 0)
            {
                --v.startDelay;
                continue;
            }

            const float filterEnv = v.filterEnv.next();
            const float ampEnv = v.ampEnv.next();
            const float noise = v.rng.bipolar();
            float mix = 0.0f;

            if (model == Model::Prophet)
            {
                // Osc B is the sync master and the poly-mod source, so it runs first.
                double wrapB = -1.0, unused = -1.0;
                const float b = v.osc[1].process (v.inc[1], w2, v.pulseWidth, -1.0, wrapB);

                double incA = v.inc[0];
                float pwA = v.pulseWidth;
                float pm = 0.0f;

                if (polyModOn)
                {
                    pm = pmEnvAmt * filterEnv + pmOscAmt * b;
                    if (pmFreq) incA *= std::exp2 (pm * 3.0f);
                    if (pmPW)   pwA += pm * 0.4f;
                    v.filter.setG (pmFilter ? v.baseG * std::exp2 (pm * 2.0f) : v.baseG);
                }

                const float a = v.osc[0].process (incA, w1, pwA, sync ? wrapB : -1.0, unused);
                mix = a * l1 + b * l2 + noise * ln;
            }
            else
            {
                double wrap1 = -1.0, unused = -1.0;
                const float o1 = v.osc[0].process (v.inc[0], w1, v.pulseWidth, -1.0, wrap1);
                const float o2 = v.osc[1].process (v.inc[1], w2, v.pulseWidth,
                                                   (model == Model::Arp && sync) ? wrap1 : -1.0, unused);
                const float o3 = v.osc[2].process (v.inc[2], w3, v.pulseWidth, -1.0, unused);
                mix = o1 * l1 + o2 * l2 + o3 * l3 + noise * ln;
            }

            const float out = v.filter.process (mix * 0.5f) * ampEnv * v.ampGain * ampMod * voiceGain;

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.addSample (ch, start + i, out);

            if (! v.ampEnv.isActive())
                break;
        }
    }
}
