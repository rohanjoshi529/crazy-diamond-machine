#include "ComboSynth.h"
#include "dsp/Denormals.h"
#include "dsp/analog/LadderFilter.h" // fastTanh
#include <cmath>

namespace CrazyDiamondMachine::Combo
{
    namespace
    {
        constexpr int controlInterval = 16;
        constexpr int topOctaveNote = 108; // masters are C8..B8

        inline int toInt (float v, int lo, int hi) noexcept { return std::clamp ((int) std::lround (v), lo, hi); }
        inline bool toBool (float v) noexcept { return v >= 0.5f; }

        /** Sine lookup (linear interpolation), built at load time; read-only afterwards. */
        struct SineTable
        {
            static constexpr int size = 2048;
            std::array<float, size + 1> values {};

            SineTable()
            {
                for (int i = 0; i <= size; ++i)
                    values[(size_t) i] = (float) std::sin (6.283185307179586 * i / size);
            }

            float operator() (double cycles) const noexcept
            {
                const double x = (cycles - std::floor (cycles)) * size;
                const auto i = std::min ((int) x, size - 1);
                const auto frac = (float) (x - i);
                return values[(size_t) i] + (values[(size_t) i + 1] - values[(size_t) i]) * frac;
            }
        };

        const SineTable sine;

        inline double frac (double x) noexcept { return x - std::floor (x); }

        /** Classic two-sided polyBLEP residual for a unit step at phase 0. */
        inline float polyBlep (double t, double dt) noexcept
        {
            if (t < dt)
            {
                const auto x = (float) (t / dt);
                return x + x - x * x - 1.0f;
            }
            if (t > 1.0 - dt)
            {
                const auto x = (float) ((t - 1.0) / dt);
                return x * x + x + x + 1.0f;
            }
            return 0.0f;
        }

        inline float blepSaw (double t, double dt) noexcept
        {
            return (float) (2.0 * t - 1.0) - polyBlep (t, dt);
        }

        /** Band-limited pulse, DC removed. */
        inline float blepPulse (double t, double dt, double width) noexcept
        {
            float v = t < width ? 1.0f : -1.0f;
            v += polyBlep (t, dt);
            v -= polyBlep (frac (t + 1.0 - width), dt);
            return v - (float) (2.0 * width - 1.0);
        }

        /** Fades out partials approaching Nyquist (inc is cycles per sample). */
        inline float nyquistFade (double inc) noexcept
        {
            return (float) std::clamp ((0.45 - inc) / 0.1, 0.0, 1.0);
        }

        // LOWREY percussive-stop decay times (seconds) and per-stop envelope slots
        enum LowreyStop { Harpsichord = 0, Vibraharp = 1, Guitar = 2, MusicBox = 3, GuitarTone = 4 };
        constexpr float lowreyDecay[5] = { 0.9f, 2.2f, 1.1f, 0.6f, 0.22f };
    }

    //==============================================================================
    ComboSynth::ComboSynth() = default;

    void ComboSynth::prepare (double newSampleRate, int)
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        stealFadeSamples = std::max (1, (int) std::lround (sampleRate * 0.003));

        for (int pc = 0; pc < 12; ++pc)
            masterBaseInc[(size_t) pc] = 440.0 * std::exp2 ((topOctaveNote + pc - 69) / 12.0) / sampleRate;

        toneCoeff = (float) (1.0 - std::exp (-2.0 * 3.14159265358979 * 1500.0 / sampleRate));
        ensemble.prepare (sampleRate);
        reset();
    }

    void ComboSynth::reset()
    {
        for (auto& v : voices)
        {
            v.active = v.held = false;
            v.note = -1;
            v.stealFade = 0;
            v.pendingNote = -1;
        }
        for (auto& f : sectionFilters)
            f.reset();
        masterCycles.fill (0.0);
        ensemble.reset();
        toneLp = clickLp = 0.0f;
        vibratoPhase = 0.0;
        controlCounter = 0;
    }

    int ComboSynth::getNumActiveVoices() const noexcept
    {
        int n = 0;
        for (const auto& v : voices)
            if (v.active)
                ++n;
        return n;
    }

    void ComboSynth::keyPhase (int note, double multiplier, double& phase, double& inc) const noexcept
    {
        const int pc = note % 12;
        const int octaves = (note - (topOctaveNote + pc)) / 12; // <= 0 except the very top keys
        const double factor = std::ldexp (multiplier, octaves);
        phase = frac (masterCycles[(size_t) pc] * factor);
        inc = masterBaseInc[(size_t) pc] * pitchFactor * factor;
    }

    //==============================================================================
    void ComboSynth::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, int numSamples)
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

    void ComboSynth::handleMidi (const juce::uint8* data, int numBytes)
    {
        if (numBytes < 1)
            return;

        const int status = data[0] & 0xF0;

        if (status == 0x90 && numBytes >= 3 && data[2] > 0)
            noteOn (data[1]);
        else if ((status == 0x80 && numBytes >= 2) || (status == 0x90 && numBytes >= 3 && data[2] == 0))
            noteOff (data[1]);
        else if (status == 0xB0 && numBytes >= 3 && (data[1] == 120 || data[1] == 123))
            for (auto& v : voices)
                v.held = false;
        else if (status == 0xE0 && numBytes >= 3)
            bend = (float) (((data[2] << 7) | data[1]) - 8192) / 8192.0f * 2.0f;
    }

    void ComboSynth::noteOn (int note)
    {
        // COMBO percussion is single-trigger: only when no other key is held.
        bool anyHeld = false;
        for (const auto& v : voices)
            anyHeld = anyHeld || v.held;

        Voice* target = nullptr;
        for (auto& v : voices)
            if (v.active && v.note == note) { target = &v; break; }

        if (target == nullptr)
            for (auto& v : voices)
                if (! v.active) { target = &v; break; }

        if (target == nullptr)
        {
            // Steal the oldest released voice, else the oldest voice.
            for (auto& v : voices)
                if (! v.held && (target == nullptr || v.age < target->age))
                    target = &v;
            if (target == nullptr)
            {
                target = &voices[0];
                for (auto& v : voices)
                    if (v.age < target->age)
                        target = &v;
            }
        }

        auto& v = *target;
        v.age = ++voiceCounter;
        const float perc = anyHeld ? 0.0f : 1.0f;

        if (v.active && v.stealFade <= 0 && v.note == note && model != Model::Lowrey)
        {
            // The same key again on a sustained model: it simply keeps sounding.
            v.held = true;
            return;
        }

        if (v.active)
        {
            // Taking over a sounding voice (or re-striking a LOWREY percussive stop):
            // fade the old note out first so nothing jumps, then start the new one.
            if (v.stealFade <= 0)
                v.stealFade = stealFadeSamples;
            v.pendingNote = note;
            v.pendingPerc = perc;
            v.held = true;
            return;
        }

        startVoice (v, note, perc);
    }

    void ComboSynth::startVoice (Voice& v, int note, float perc)
    {
        v.note = note;
        v.active = v.held = true;
        v.time = 0.0;
        v.gate = 0.0f;
        v.perc = perc;
        v.click = 1.0f;
        v.guitarLp = 0.0f;
        v.decays.fill (1.0f);
        v.stealFade = 0;
        v.pendingNote = -1;
        for (auto& p : v.phases)
            p = rng.unipolar(); // free-running tonewheels: random phase at key-down
    }

    void ComboSynth::noteOff (int note)
    {
        for (auto& v : voices)
        {
            if (v.stealFade > 0 && v.pendingNote == note)
            {
                v.pendingNote = -1; // released before it started: the voice just fades out
                v.held = false;
            }
            else if (v.held && v.note == note && v.stealFade <= 0)
            {
                v.held = false;
                v.click = std::max (v.click, 0.4f); // release click on the organ contacts
            }
        }
    }

    //==============================================================================
    void ComboSynth::updateControl (int numSamples)
    {
        model = (Model) toInt (params.model, 0, 2);

        float attack = 0.003f, release = 0.02f, vibCents = 0.0f, vibRate = 6.0f;
        switch (model)
        {
            case Model::Lowrey:
                release = std::max (0.03f, params.lwSustain);
                vibCents = std::clamp (params.lwVibratoDepth, 0.0f, 1.0f) * 50.0f;
                vibRate = std::clamp (params.lwVibratoRate, 3.0f, 9.0f);
                break;
            case Model::Solina:
                attack = std::max (0.005f, params.solCrescendo);
                release = std::max (0.03f, params.solSustain);
                break;
            case Model::Combo:
            default:
                attack = 0.002f;
                release = 0.015f;
                vibCents = std::clamp (params.cmVibrato, 0.0f, 1.0f) * 15.0f;
                vibRate = 6.9f;
                break;
        }

        attackStep = (float) (1.0 / (attack * sampleRate));
        releaseMul = (float) std::exp (-4.6 / (release * sampleRate));

        vibratoPhase = frac (vibratoPhase + vibRate * numSamples / sampleRate);
        const double cents = bend * 100.0 + vibCents * std::sin (6.283185307179586 * vibratoPhase);
        pitchFactor = std::exp2 (cents / 1200.0);

        for (size_t i = 0; i < decayMul.size(); ++i)
            decayMul[i] = (float) std::exp (-1.0 / (lowreyDecay[i] * sampleRate));
        percMul = (float) std::exp (-1.0 / ((toBool (params.percDecay) ? 0.5 : 0.15) * sampleRate));
        clickMul = (float) std::exp (-1.0 / (0.003 * sampleRate));

        const bool percOn = toBool (params.percOn);
        for (int k = 0; k < numDrawbars; ++k)
        {
            const float setting = std::clamp (params.drawbars[(size_t) k], 0.0f, 8.0f);
            // About 3 dB per drawbar step; the 1' drawbar is cancelled while percussion is on.
            drawbarAmps[(size_t) k] = (setting <= 0.0f || (percOn && k == numDrawbars - 1))
                                        ? 0.0f : std::pow (10.0f, -(8.0f - setting) * 0.15f);
        }

        if (model == Model::Solina)
        {
            const float octaves = std::clamp (params.solTone, -1.0f, 1.0f);
            const float hz[4] = { 6500.0f, 2300.0f, 1400.0f, 500.0f };
            const float q[4]  = { 0.7f, 0.9f, 1.2f, 0.8f };
            for (size_t i = 0; i < 4; ++i)
                sectionCoeffs[i] = Tapes::SvfCoeffs::make (hz[i] * std::exp2 (octaves), q[i], sampleRate);
        }
    }

    float ComboSynth::renderLowrey (Voice& v) noexcept
    {
        double p8, i8, p4, i4, p2, i2, p1, i1;
        keyPhase (v.note, 1.0, p8, i8);
        keyPhase (v.note, 2.0, p4, i4);
        keyPhase (v.note, 4.0, p2, i2);
        keyPhase (v.note, 8.0, p1, i1);

        const float f8 = nyquistFade (i8), f4 = nyquistFade (i4), f2 = nyquistFade (i2), f1 = nyquistFade (i1);

        for (size_t i = 0; i < decayMul.size(); ++i)
            v.decays[i] = Dsp::flushTiny (v.decays[i] * decayMul[i]);

        const float flute = (sine (p8) * f8 + 0.08f * sine (p4) * f4);
        const float harpsichord = (0.6f * blepPulse (p4, i4, 0.12) * f4 + 0.4f * blepPulse (p8, i8, 0.25) * f8) * v.decays[Harpsichord];
        const float vibraharp = (sine (p8) * f8 + 0.2f * sine (p2) * f2) * v.decays[Vibraharp];

        // Guitar: a plucked saw whose brightness falls quickly after the attack.
        const float guitarHz = 500.0f + 5000.0f * v.decays[GuitarTone];
        const float guitarCoeff = std::min (1.0f, 6.2831853f * guitarHz / (float) sampleRate);
        v.guitarLp = Dsp::flushTiny (v.guitarLp + guitarCoeff * (blepSaw (p8, i8) * f8 - v.guitarLp));
        const float guitar = v.guitarLp * v.decays[Guitar];

        const float musicBox = (sine (p2) * f2 + 0.3f * sine (p1) * f1) * v.decays[MusicBox];

        const float sum = std::clamp (params.lwFlute, 0.0f, 1.0f) * flute
                        + std::clamp (params.lwHarpsichord, 0.0f, 1.0f) * harpsichord
                        + std::clamp (params.lwVibraharp, 0.0f, 1.0f) * vibraharp
                        + std::clamp (params.lwGuitar, 0.0f, 1.0f) * guitar
                        + std::clamp (params.lwMusicBox, 0.0f, 1.0f) * musicBox;

        // Only percussive stops on: the voice is finished once its longest decay is.
        if (params.lwFlute < 1.0e-3f && v.decays[Vibraharp] < 1.0e-4f)
            v.active = false;

        return sum * 0.22f;
    }

    void ComboSynth::renderSolina (Voice& v, std::array<float, 4>& sections) noexcept
    {
        double p8, i8, p4, i4, p16, i16;
        keyPhase (v.note, 1.0, p8, i8);
        keyPhase (v.note, 2.0, p4, i4);
        keyPhase (v.note, 0.5, p16, i16);

        const float saw8 = blepSaw (p8, i8) * nyquistFade (i8);
        const float saw4 = blepSaw (p4, i4) * nyquistFade (i4);
        const float saw16 = blepSaw (p16, i16) * nyquistFade (i16);

        sections[0] += (saw8 + 0.5f * saw4) * std::clamp (params.solViolin, 0.0f, 1.0f);
        sections[1] += saw8 * std::clamp (params.solViola, 0.0f, 1.0f);
        sections[2] += (saw8 + 0.6f * saw16) * std::clamp (params.solCello, 0.0f, 1.0f);
        if (v.note < bassSplitNote)
            sections[3] += saw16 * std::clamp (params.solBass, 0.0f, 1.0f);
    }

    float ComboSynth::renderCombo (Voice& v) noexcept
    {
        const double f = 440.0 * std::exp2 ((v.note - 69) / 12.0) * pitchFactor / sampleRate;

        float sum = 0.0f;
        for (int k = 0; k < numDrawbars; ++k)
        {
            const auto ki = (size_t) k;
            const double inc = f * drawbarHarmonics[ki];
            v.phases[ki] = frac (v.phases[ki] + inc);
            if (drawbarAmps[ki] > 0.0f)
                sum += drawbarAmps[ki] * sine (v.phases[ki]) * nyquistFade (inc);
        }

        float out = sum * 0.11f;

        if (toBool (params.percOn) && v.perc > 1.0e-5f)
        {
            const size_t k = toInt (params.percHarmonic, 0, 1) == 0 ? 3 : 4; // 4' or 2 2/3'
            const float volume = toBool (params.percSoft) ? 0.18f : 0.35f;
            out += sine (v.phases[k]) * v.perc * volume * nyquistFade (f * drawbarHarmonics[k]);
        }
        v.perc = Dsp::flushTiny (v.perc * percMul);

        if (v.click > 1.0e-4f)
        {
            out += rng.bipolar() * v.click * std::clamp (params.keyClick, 0.0f, 1.0f) * 0.25f;
            v.click = Dsp::flushTiny (v.click * clickMul);
        }

        return out;
    }

    void ComboSynth::renderRange (juce::AudioBuffer<float>& buffer, int start, int end)
    {
        const int numChannels = buffer.getNumChannels();
        const float level = std::clamp (params.level, 0.0f, 1.0f);

        for (int i = start; i < end; ++i)
        {
            if (controlCounter <= 0)
            {
                updateControl (controlInterval);
                controlCounter = controlInterval;
            }
            --controlCounter;

            // Divide-down masters
            for (size_t pc = 0; pc < 12; ++pc)
            {
                masterCycles[pc] += masterBaseInc[pc] * pitchFactor;
                if (masterCycles[pc] >= masterWrap)
                    masterCycles[pc] -= masterWrap;
            }

            float mono = 0.0f;
            std::array<float, 4> sections {};

            for (auto& v : voices)
            {
                if (! v.active)
                    continue;

                if (v.stealFade > 0)
                {
                    v.gate = std::max (0.0f, v.gate - 1.0f / (float) stealFadeSamples);
                    if (--v.stealFade == 0 || v.gate <= 0.0f)
                    {
                        v.stealFade = 0;
                        if (v.pendingNote >= 0)
                            startVoice (v, v.pendingNote, v.pendingPerc);
                        else
                            v.active = v.held = false;
                    }
                }
                else if (v.held)
                    v.gate = std::min (1.0f, v.gate + attackStep);
                else
                    v.gate = Dsp::flushTiny (v.gate * releaseMul);

                v.time += 1.0 / sampleRate;

                switch (model)
                {
                    case Model::Lowrey:
                        mono += renderLowrey (v) * v.gate;
                        break;
                    case Model::Solina:
                    {
                        std::array<float, 4> voiceSections {};
                        renderSolina (v, voiceSections);
                        for (size_t s = 0; s < 4; ++s)
                            sections[s] += voiceSections[s] * v.gate;
                        break;
                    }
                    case Model::Combo:
                    default:
                        mono += renderCombo (v) * v.gate;
                        break;
                }

                if (! v.held && v.gate < 1.0e-4f)
                    v.active = false;
            }

            float left, right;

            if (model == Model::Solina)
            {
                float strings = 0.0f, unusedBand = 0.0f;
                for (size_t s = 0; s < 4; ++s)
                {
                    float lp = 0.0f;
                    unusedBand = sectionFilters[s].process (sectionCoeffs[s], sections[s], lp);
                    strings += lp;
                }
                juce::ignoreUnused (unusedBand);
                ensemble.process (strings * 0.12f, params.solEnsemble, left, right);
            }
            else
            {
                if (model == Model::Lowrey)
                {
                    // Brilliance: tilt around 1.5 kHz
                    const float tilt = std::clamp (params.lwBrilliance, -1.0f, 1.0f);
                    toneLp = Dsp::flushTiny (toneLp + toneCoeff * (mono - toneLp));
                    mono = tilt < 0.0f ? mono + (toneLp - mono) * -tilt : mono + (mono - toneLp) * tilt;
                }
                else
                {
                    const float drive = 1.0f + 5.0f * std::clamp (params.cmDrive, 0.0f, 1.0f);
                    mono = Analog::fastTanh (mono * drive) / std::sqrt (drive);
                }

                // Keep flushing the ensemble delay line so switching back to SOLINA starts clean.
                float unusedL, unusedR;
                ensemble.process (0.0f, 0.0f, unusedL, unusedR);
                left = right = mono;
            }

            left = 2.0f * Analog::fastTanh (0.5f * left * level);
            right = 2.0f * Analog::fastTanh (0.5f * right * level);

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
