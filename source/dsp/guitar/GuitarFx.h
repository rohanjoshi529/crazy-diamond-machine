#pragma once

#include "Biquad.h"
#include "dsp/analog/LadderFilter.h" // fastTanh
#include <array>
#include <vector>

namespace CrazyDiamondMachine::Guitar
{
    using Analog::fastTanh;

    //==============================================================================
    /** Feed-forward compressor with a peak-ish detector (guitar sustainer style). */
    class Compressor
    {
    public:
        void prepare (double sampleRate) noexcept
        {
            attack = (float) std::exp (-1.0 / (0.004 * sampleRate));
            release = (float) std::exp (-1.0 / (0.18 * sampleRate));
            env = 0.0f;
        }

        /** amount 0 = bypass, 1 = heavy squash. Call off the per-sample path. */
        void setAmount (float amount) noexcept
        {
            amt = std::clamp (amount, 0.0f, 1.0f);
            const float thresholdDb = -6.0f - 30.0f * amt;
            threshold = std::pow (10.0f, thresholdDb / 20.0f);
            slope = 1.0f - 1.0f / (1.0f + 7.0f * amt);
            makeup = std::pow (10.0f, -thresholdDb * slope * 0.7f / 20.0f);
        }

        float process (float x) noexcept
        {
            if (amt <= 0.0f)
                return x;

            const float level = std::abs (x);
            env = level > env ? level + attack * (env - level) : level + release * (env - level);
            const float gain = env > threshold ? std::pow (threshold / env, slope) : 1.0f;
            return x * gain * makeup;
        }

    private:
        float attack = 0.9f, release = 0.999f, env = 0.0f;
        float amt = 0.0f, threshold = 1.0f, slope = 0.0f, makeup = 1.0f;
    };

    //==============================================================================
    /** Light overdrive or fuzz with a post tone control. */
    class Drive
    {
    public:
        enum class Type { Overdrive = 0, Fuzz = 1 };

        void prepare (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate;
            tight.set (Biquad::Type::HighPass, 110.0, 0.7, 0.0, sampleRate);
            tight.reset();
            toneFilter.reset();
        }

        void set (Type newType, float drive, float tone) noexcept
        {
            type = newType;
            amount = std::clamp (drive, 0.0f, 1.0f);
            gain = type == Type::Fuzz ? 1.0f + 60.0f * amount : 1.0f + 14.0f * amount;
            const double hz = 900.0 * std::exp2 ((std::clamp (tone, -1.0f, 1.0f) + 1.0f) * 2.4f);
            toneFilter.set (Biquad::Type::LowPass, hz, 0.6, 0.0, sampleRate);
        }

        float process (float x) noexcept
        {
            if (amount <= 0.0f)
                return x;

            const float t = tight.process (x) * gain;
            float y;
            if (type == Type::Fuzz)
                y = (fastTanh (3.0f * fastTanh (t + 0.3f)) - fastTanh (3.0f * fastTanh (0.3f))) * 0.45f;
            else
                y = (fastTanh (t + 0.15f) - fastTanh (0.15f)) * 0.9f; // asymmetric: even harmonics

            const float shaped = toneFilter.process (y);
            // Blend so low drive settings stay close to clean.
            const float blend = std::min (1.0f, amount * 3.0f);
            return x * (1.0f - blend) + shaped * blend;
        }

    private:
        double sampleRate = 44100.0;
        Type type = Type::Overdrive;
        float amount = 0.0f, gain = 1.0f;
        Biquad tight, toneFilter;
    };

    //==============================================================================
    /**
        Clean-loud British valve amp in the Hiwatt mould: lots of headroom, a bright and
        tight tone stack, and a power stage that compresses gently when pushed.
    */
    class TubeAmp
    {
    public:
        void prepare (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate;
            for (auto* f : { &bass, &mid, &treble, &presence, &bright })
                f->reset();
            sag = 0.0f;
            sagCoeff = (float) (1.0 - std::exp (-1.0 / (0.08 * sampleRate)));
        }

        void set (float gain, float bassAmount, float middle, float trebleAmount, float presenceAmount, float master) noexcept
        {
            preGain = 1.0f + 5.0f * std::clamp (gain, 0.0f, 1.0f);
            powerDrive = 0.6f + 2.4f * std::clamp (master, 0.0f, 1.0f);
            bass.set (Biquad::Type::LowShelf, 110.0, 0.7, 10.0 * std::clamp (bassAmount, -1.0f, 1.0f), sampleRate);
            mid.set (Biquad::Type::Peak, 700.0, 0.8, 9.0 * std::clamp (middle, -1.0f, 1.0f), sampleRate);
            treble.set (Biquad::Type::HighShelf, 2800.0, 0.7, 10.0 * std::clamp (trebleAmount, -1.0f, 1.0f), sampleRate);
            presence.set (Biquad::Type::HighShelf, 4500.0, 0.7, 8.0 * std::clamp (presenceAmount, 0.0f, 1.0f), sampleRate);
            bright.set (Biquad::Type::HighShelf, 1800.0, 0.6, 3.0, sampleRate);
        }

        float process (float x) noexcept
        {
            // Preamp: one gently asymmetric triode stage, mostly clean.
            float y = fastTanh (preGain * bright.process (x) + 0.05f) - fastTanh (0.05f);

            y = treble.process (mid.process (bass.process (y)));

            // Power stage with a little supply sag (squeezes loud peaks, adds bloom).
            sag += sagCoeff * (std::abs (y) - sag);
            const float drive = powerDrive / (1.0f + 0.5f * sag * powerDrive);
            y = fastTanh (drive * y) / std::sqrt (powerDrive);

            return presence.process (y);
        }

    private:
        double sampleRate = 44100.0;
        float preGain = 1.0f, powerDrive = 1.0f, sag = 0.0f, sagCoeff = 0.001f;
        Biquad bass, mid, treble, presence, bright;
    };

    //==============================================================================
    /**
        4x12 closed-back cabinet as a filter (no impulse response files): low-end
        resonance around 100 Hz, a scooped low-mid, the speaker presence peak, and the
        steep roll-off above ~5 kHz that makes a guitar speaker sound like one.
    */
    class Cabinet
    {
    public:
        void prepare (double sampleRate) noexcept
        {
            stages[0].set (Biquad::Type::HighPass, 70.0, 0.8, 0.0, sampleRate);
            stages[1].set (Biquad::Type::Peak, 110.0, 1.4, 4.0, sampleRate);
            stages[2].set (Biquad::Type::Peak, 420.0, 1.0, -3.5, sampleRate);
            stages[3].set (Biquad::Type::Peak, 2400.0, 1.6, 3.5, sampleRate);
            stages[4].set (Biquad::Type::LowPass, 5200.0, 0.75, 0.0, sampleRate);
            stages[5].set (Biquad::Type::LowPass, 6000.0, 0.6, 0.0, sampleRate);
            stages[6].set (Biquad::Type::Peak, 7800.0, 3.0, -8.0, sampleRate);
            for (auto& s : stages)
                s.reset();
        }

        float process (float x) noexcept
        {
            for (auto& s : stages)
                x = s.process (x);
            return x;
        }

    private:
        std::array<Biquad, 7> stages;
    };

    //==============================================================================
    /**
        Tape echo: a modulated delay line (wow and flutter), with tape saturation and
        darkening filters inside the feedback loop so each repeat gets warmer and softer.
    */
    class TapeEcho
    {
    public:
        static constexpr double maxSeconds = 2.0;

        void prepare (double newSampleRate)
        {
            sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
            buffer.assign ((size_t) (maxSeconds * sampleRate) + 8, 0.0f);
            reset();
        }

        void reset() noexcept
        {
            std::fill (buffer.begin(), buffer.end(), 0.0f);
            writeIndex = 0;
            wowPhase = flutterPhase = 0.0;
            smoothedDelay = -1.0;
            loopHp.reset();
            loopLp.reset();
        }

        void set (double seconds, float newFeedback, float wowAmount, float tone) noexcept
        {
            targetDelay = std::clamp (seconds, 0.01, maxSeconds - 0.05) * sampleRate;
            feedback = std::clamp (newFeedback, 0.0f, 0.95f);
            wow = std::clamp (wowAmount, 0.0f, 1.0f);
            loopHp.set (Biquad::Type::HighPass, 160.0, 0.6, 0.0, sampleRate);
            loopLp.set (Biquad::Type::LowPass, 3200.0 * std::exp2 (std::clamp (tone, -1.0f, 1.0f) * 1.2), 0.6, 0.0, sampleRate);
        }

        /** Returns the wet (echo) signal for one input sample. */
        float process (float in) noexcept
        {
            if (smoothedDelay < 0.0)
                smoothedDelay = targetDelay;
            // Changing the delay time glides like a tape-speed change rather than clicking.
            smoothedDelay += (targetDelay - smoothedDelay) * (2.0 / sampleRate * 3.0);

            wowPhase += 0.55 / sampleRate;     wowPhase -= std::floor (wowPhase);
            flutterPhase += 6.5 / sampleRate;  flutterPhase -= std::floor (flutterPhase);
            const double modulation = wow * (0.0025 * std::sin (6.283185307 * wowPhase)
                                             + 0.0004 * std::sin (6.283185307 * flutterPhase)) * sampleRate;

            const auto size = (double) buffer.size();
            double readPos = (double) writeIndex - std::clamp (smoothedDelay + modulation, 2.0, size - 4.0);
            if (readPos < 0.0)
                readPos += size;

            const auto i0 = (size_t) readPos;
            const auto i1 = (i0 + 1) % buffer.size();
            const auto frac = (float) (readPos - (double) i0);
            const float wet = buffer[i0] + (buffer[i1] - buffer[i0]) * frac;

            const float loop = fastTanh (loopLp.process (loopHp.process (wet)) * 1.2f) / 1.2f;
            buffer[writeIndex] = fastTanh (in + feedback * loop);
            writeIndex = (writeIndex + 1) % buffer.size();
            return wet;
        }

    private:
        double sampleRate = 44100.0;
        std::vector<float> buffer;
        size_t writeIndex = 0;
        double targetDelay = 10000.0, smoothedDelay = -1.0;
        double wowPhase = 0.0, flutterPhase = 0.0;
        float feedback = 0.4f, wow = 0.3f;
        Biquad loopHp, loopLp;
    };

    //==============================================================================
    /** Small stereo feedback-delay-network hall (4 lines, Hadamard mixing, damped). */
    class FdnReverb
    {
    public:
        void prepare (double newSampleRate)
        {
            sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
            for (size_t i = 0; i < 4; ++i)
            {
                lines[i].assign ((size_t) (baseMs[i] * 0.001 * 1.6 * sampleRate) + 4, 0.0f);
                positions[i] = 0;
                damp[i] = 0.0f;
            }
            dampCoeff = (float) (1.0 - std::exp (-2.0 * 3.14159265358979 * 5000.0 / sampleRate));
            setSize (0.5f);
        }

        void setSize (float size) noexcept
        {
            const double s = std::clamp ((double) size, 0.0, 1.0);
            const double rt60 = 0.8 + 6.0 * s;
            for (size_t i = 0; i < 4; ++i)
            {
                lengths[i] = std::clamp ((int) (baseMs[i] * 0.001 * (0.6 + s) * sampleRate), 8, (int) lines[i].size() - 1);
                gains[i] = (float) std::pow (10.0, -3.0 * lengths[i] / (rt60 * sampleRate));
            }
        }

        void process (float in, float& left, float& right) noexcept
        {
            float out[4];
            for (size_t i = 0; i < 4; ++i)
            {
                const auto& line = lines[i];
                int readPos = positions[i] - lengths[i];
                if (readPos < 0)
                    readPos += (int) line.size();
                damp[i] += dampCoeff * (line[(size_t) readPos] - damp[i]);
                out[i] = damp[i] * gains[i];
            }

            // Hadamard 4x4 (orthogonal, scaled by 1/2)
            const float h0 = 0.5f * (out[0] + out[1] + out[2] + out[3]);
            const float h1 = 0.5f * (out[0] - out[1] + out[2] - out[3]);
            const float h2 = 0.5f * (out[0] + out[1] - out[2] - out[3]);
            const float h3 = 0.5f * (out[0] - out[1] - out[2] + out[3]);
            const float feed[4] = { h0, h1, h2, h3 };

            for (size_t i = 0; i < 4; ++i)
            {
                lines[i][(size_t) positions[i]] = feed[i] + in * 0.35f;
                positions[i] = (positions[i] + 1) % (int) lines[i].size();
            }

            left = out[0] + out[2];
            right = out[1] + out[3];
        }

    private:
        static constexpr double baseMs[4] = { 37.3, 42.7, 49.9, 55.1 };
        double sampleRate = 44100.0;
        std::array<std::vector<float>, 4> lines;
        std::array<int, 4> positions {}, lengths {};
        std::array<float, 4> gains {}, damp {};
        float dampCoeff = 0.5f;
    };
}
