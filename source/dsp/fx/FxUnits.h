#pragma once

#include "dsp/Denormals.h"
#include "dsp/analog/LadderFilter.h" // fastTanh
#include "dsp/guitar/Biquad.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace CrazyDiamondMachine::Fx
{
    using Guitar::Biquad;
    using Analog::fastTanh;

    constexpr double twoPi = 6.283185307179586;

    /** Linear-interpolated read from a circular buffer, `delay` samples behind writeIndex. */
    inline float readDelay (const std::vector<float>& buffer, size_t writeIndex, double delay) noexcept
    {
        const auto size = (double) buffer.size();
        double pos = (double) writeIndex - delay;
        while (pos < 0.0)
            pos += size;
        const auto i0 = (size_t) pos;
        const auto i1 = (i0 + 1) % buffer.size();
        const auto frac = (float) (pos - (double) i0);
        return buffer[i0] + (buffer[i1] - buffer[i0]) * frac;
    }

    //==============================================================================
    /** Stereo 6-stage phaser with feedback; the two sides sweep 90 degrees apart. */
    class Phaser
    {
    public:
        void prepare (double newSampleRate) noexcept { sampleRate = newSampleRate; reset(); }

        void reset() noexcept
        {
            for (auto& side : sides)
            {
                side.x1.fill (0.0f);
                side.y1.fill (0.0f);
                side.feedback = 0.0f;
            }
            phase = 0.0;
        }

        /** Control rate. rate Hz, depth/feedback 0..1. */
        void update (int numSamples, float rate, float depth, float feedbackAmount) noexcept
        {
            phase += rate * numSamples / sampleRate;
            phase -= std::floor (phase);
            feedback = 0.85f * std::clamp (feedbackAmount, 0.0f, 1.0f);

            for (size_t s = 0; s < 2; ++s)
            {
                const double lfo = 0.5 - 0.5 * std::cos (twoPi * (phase + 0.25 * (double) s));
                const double hz = 180.0 * std::exp2 (std::clamp ((double) depth, 0.0, 1.0) * 5.5 * lfo);
                const double t = std::tan (3.14159265358979 * std::min (hz, 0.45 * sampleRate) / sampleRate);
                sides[s].a = (float) ((t - 1.0) / (t + 1.0));
            }
        }

        /** Returns the phased (wet) signal for one side. */
        float process (size_t side, float x) noexcept
        {
            auto& s = sides[side];
            float v = x + s.feedback * feedback;
            for (size_t i = 0; i < stages; ++i)
            {
                const float y = s.a * v + s.x1[i] - s.a * s.y1[i];
                s.x1[i] = v;
                s.y1[i] = Dsp::flushTiny (y);
                v = y;
            }
            s.feedback = Dsp::flushTiny (fastTanh (v));
            return 0.5f * (x + v); // the notches come from summing with the dry path
        }

    private:
        static constexpr size_t stages = 6;
        struct Side
        {
            std::array<float, stages> x1 {}, y1 {};
            float a = 0.0f, feedback = 0.0f;
        };

        double sampleRate = 44100.0, phase = 0.0;
        float feedback = 0.0f;
        std::array<Side, 2> sides;
    };

    //==============================================================================
    /**
        Rotary speaker: the signal splits at 800 Hz into a treble horn and a bass drum,
        each spinning with its own inertia (the horn speeds up and slows down faster than
        the drum). Rotation gives Doppler pitch shift (a modulated delay) and amplitude
        modulation; two virtual mics on opposite sides give the stereo swirl.
    */
    class Rotary
    {
    public:
        void prepare (double newSampleRate)
        {
            sampleRate = newSampleRate;
            const auto size = (size_t) (0.012 * sampleRate) + 8;
            for (auto& b : hornBuffer) b.assign (size, 0.0f);
            for (auto& b : drumBuffer) b.assign (size, 0.0f);
            lowA.set (Biquad::Type::LowPass, 800.0, 0.7071, 0.0, sampleRate);
            lowB.set (Biquad::Type::LowPass, 800.0, 0.7071, 0.0, sampleRate);
            highA.set (Biquad::Type::HighPass, 800.0, 0.7071, 0.0, sampleRate);
            highB.set (Biquad::Type::HighPass, 800.0, 0.7071, 0.0, sampleRate);
            reset();
        }

        void reset() noexcept
        {
            for (auto& b : hornBuffer) std::fill (b.begin(), b.end(), 0.0f);
            for (auto& b : drumBuffer) std::fill (b.begin(), b.end(), 0.0f);
            writeIndex = 0;
            for (auto* f : { &lowA, &lowB, &highA, &highB })
                f->reset();
            hornPhase = drumPhase = 0.0;
            hornRate = 0.8;
            drumRate = 0.67;
        }

        /** Control rate: fast = tremolo, else chorale; inertia ramps the rotor speeds. */
        void update (int numSamples, bool fast, float newDrive, float newBalance, float newSpread) noexcept
        {
            const double dt = numSamples / sampleRate;
            const double hornTarget = fast ? 6.8 : 0.8, drumTarget = fast ? 5.7 : 0.67;
            const double hornTau = hornTarget > hornRate ? 0.7 : 1.0;   // seconds
            const double drumTau = drumTarget > drumRate ? 3.5 : 4.5;
            hornRate += (hornTarget - hornRate) * (1.0 - std::exp (-dt / hornTau));
            drumRate += (drumTarget - drumRate) * (1.0 - std::exp (-dt / drumTau));

            drive = 1.0f + 6.0f * std::clamp (newDrive, 0.0f, 1.0f);
            balance = std::clamp (newBalance, 0.0f, 1.0f);
            spread = std::clamp (newSpread, 0.0f, 1.0f);
        }

        double getHornRate() const noexcept { return hornRate; }

        void process (float inLeft, float inRight, float& outLeft, float& outRight) noexcept
        {
            float x = 0.5f * (inLeft + inRight);
            x = fastTanh (x * drive) / std::sqrt (drive); // the speaker's valve amp

            const float low = lowB.process (lowA.process (x));
            const float high = highB.process (highA.process (x));

            hornPhase += hornRate / sampleRate;  hornPhase -= std::floor (hornPhase);
            drumPhase += drumRate / sampleRate;  drumPhase -= std::floor (drumPhase);

            for (auto& b : hornBuffer) b[writeIndex] = Dsp::flushTiny (high);
            for (auto& b : drumBuffer) b[writeIndex] = Dsp::flushTiny (low);

            float out[2];
            for (size_t m = 0; m < 2; ++m)
            {
                // Mic m sits on the opposite side for m = 1 (spread 1) or the same side (spread 0).
                const double offset = 0.5 * spread * (double) m;
                const double h = twoPi * (hornPhase + offset);
                const double d = twoPi * (drumPhase + offset);

                const double hornDelay = (1.6 + 0.9 * std::sin (h)) * 0.001 * sampleRate;
                const double drumDelay = (2.0 + 0.3 * std::sin (d)) * 0.001 * sampleRate;
                const float hornGain = 0.65f + 0.35f * (float) std::cos (h);
                const float drumGain = 0.8f + 0.2f * (float) std::cos (d);

                const float horn = readDelay (hornBuffer[m], writeIndex, hornDelay) * hornGain;
                const float drum = readDelay (drumBuffer[m], writeIndex, drumDelay) * drumGain;
                out[m] = (2.0f * balance) * horn + (2.0f * (1.0f - balance)) * drum;
            }

            writeIndex = (writeIndex + 1) % hornBuffer[0].size();
            outLeft = out[0];
            outRight = out[1];
        }

    private:
        double sampleRate = 44100.0;
        std::array<std::vector<float>, 2> hornBuffer, drumBuffer;
        size_t writeIndex = 0;
        Biquad lowA, lowB, highA, highB;
        double hornPhase = 0.0, drumPhase = 0.0, hornRate = 0.8, drumRate = 0.67;
        float drive = 1.0f, balance = 0.5f, spread = 1.0f;
    };

    //==============================================================================
    /**
        Multi-head drum echo in the style of the Binson Echorec: one recording and four
        playback heads at 1x, 2x, 3x and 4x the head spacing. A head selector picks which
        heads play; Swell feeds the active heads back. Each head's gain is smoothed so
        changing the selection never clicks; the spacing glides like a change of drum speed.
    */
    class MultiHeadEcho
    {
    public:
        static constexpr int numHeads = 4;
        static constexpr double maxSpacing = 0.6; // seconds (a 1/4-note spacing down to 100 bpm)

        /** Head combinations for the selector (bit 0 = head 1). APPEND only (stored in a parameter). */
        static constexpr std::array<int, 12> headMasks { 0b0001, 0b0010, 0b0100, 0b1000, 0b0011, 0b0110,
                                                          0b1100, 0b0101, 0b1010, 0b0111, 0b1110, 0b1111 };

        void prepare (double newSampleRate)
        {
            sampleRate = newSampleRate;
            buffer.assign ((size_t) (sampleRate * (maxSpacing * numHeads + 0.1)) + 8, 0.0f);
            loopHp.set (Biquad::Type::HighPass, 120.0, 0.6, 0.0, sampleRate);
            headStep = (float) (1.0 - std::exp (-1.0 / (0.03 * sampleRate)));
            reset();
        }

        void reset() noexcept
        {
            std::fill (buffer.begin(), buffer.end(), 0.0f);
            writeIndex = 0;
            headGains.fill (0.0f);
            spacing = -1.0;
            loopHp.reset();
            loopLp.reset();
            wowPhase = 0.0;
        }

        void update (int headSelection, double spacingSeconds, float swell, float tone, float wow) noexcept
        {
            const int mask = headMasks[(size_t) std::clamp (headSelection, 0, (int) headMasks.size() - 1)];
            int count = 0;
            for (int h = 0; h < numHeads; ++h)
                count += (mask >> h) & 1;
            headTargetScale = 1.0f / std::sqrt ((float) std::max (1, count));
            headMask = mask;

            targetSpacing = std::clamp (spacingSeconds, 0.03, maxSpacing) * sampleRate;
            if (spacing < 0.0)
                spacing = targetSpacing;

            feedback = 0.9f * std::clamp (swell, 0.0f, 1.0f);
            wowDepth = std::clamp (wow, 0.0f, 1.0f);
            loopLp.set (Biquad::Type::LowPass, 2500.0 * std::exp2 (std::clamp (tone, -1.0f, 1.0f) * 1.3), 0.6, 0.0, sampleRate);
        }

        void process (float inLeft, float inRight, float& outLeft, float& outRight) noexcept
        {
            if (spacing < 0.0)
                spacing = targetSpacing; // after a reset: start at the set spacing, no sweep up from zero
            spacing += (targetSpacing - spacing) * (3.0 / sampleRate * 2.0); // drum speed glides (~0.17 s)
            wowPhase += 0.9 / sampleRate;
            wowPhase -= std::floor (wowPhase);
            const double mod = 1.0 + 0.002 * wowDepth * std::sin (twoPi * wowPhase);

            float heads[numHeads];
            float sum = 0.0f;
            for (int h = 0; h < numHeads; ++h)
            {
                const float target = ((headMask >> h) & 1) ? headTargetScale : 0.0f;
                auto& g = headGains[(size_t) h];
                g += (target - g) * headStep; // ~30 ms: selecting heads never clicks
                heads[h] = g > 1.0e-5f ? readDelay (buffer, writeIndex, spacing * (h + 1) * mod) * g : 0.0f;
                sum += heads[h];
            }

            const float loop = fastTanh (loopLp.process (loopHp.process (sum)) * feedback);
            buffer[writeIndex] = Dsp::flushTiny (fastTanh (0.5f * (inLeft + inRight) + loop));
            writeIndex = (writeIndex + 1) % buffer.size();

            // Odd heads lean left, even heads lean right.
            outLeft = heads[0] + heads[2] + 0.5f * (heads[1] + heads[3]);
            outRight = heads[1] + heads[3] + 0.5f * (heads[0] + heads[2]);
        }

    private:
        double sampleRate = 44100.0;
        std::vector<float> buffer;
        size_t writeIndex = 0;
        std::array<float, numHeads> headGains {};
        int headMask = 1;
        float headTargetScale = 1.0f, headStep = 0.001f, feedback = 0.3f, wowDepth = 0.0f;
        double spacing = -1.0, targetSpacing = 10000.0, wowPhase = 0.0;
        Biquad loopHp, loopLp;
    };

    //==============================================================================
    /**
        Stereo hall: pre-delay, input diffusion (4 allpasses), then an 8-line feedback
        delay network with Hadamard mixing and per-line high-frequency damping.
        Loop gains are set from the RT60, so it is stable at every setting.
    */
    class HallReverb
    {
    public:
        static constexpr size_t numLines = 8;

        void prepare (double newSampleRate)
        {
            sampleRate = newSampleRate;
            for (size_t i = 0; i < numLines; ++i)
                lines[i].assign ((size_t) (lineMs[i] * 0.001 * 1.5 * sampleRate) + 8, 0.0f);
            for (size_t i = 0; i < diffusers.size(); ++i)
                diffusers[i].assign ((size_t) (diffuserMs[i] * 0.001 * sampleRate) + 2, 0.0f);
            preDelay.assign ((size_t) (0.25 * sampleRate) + 8, 0.0f);
            reset();
            set (0.6f, 3.0f, 0.4f, 0.0f);
        }

        void reset() noexcept
        {
            for (auto& l : lines) std::fill (l.begin(), l.end(), 0.0f);
            for (auto& d : diffusers) std::fill (d.begin(), d.end(), 0.0f);
            std::fill (preDelay.begin(), preDelay.end(), 0.0f);
            linePos.fill (0);
            diffuserPos.fill (0);
            damp.fill (0.0f);
            preDelayPos = 0;
        }

        /** size 0..1, decay = RT60 seconds, damping 0..1, preDelaySeconds 0..0.25. */
        void set (float size, float decaySeconds, float damping, float preDelaySeconds) noexcept
        {
            const double scale = 0.5 + std::clamp ((double) size, 0.0, 1.0);
            const double rt60 = std::clamp ((double) decaySeconds, 0.1, 30.0);
            for (size_t i = 0; i < numLines; ++i)
            {
                lengths[i] = std::clamp ((int) (lineMs[i] * 0.001 * scale * sampleRate), 8, (int) lines[i].size() - 2);
                gains[i] = (float) std::pow (10.0, -3.0 * lengths[i] / (rt60 * sampleRate));
            }
            dampCoeff = (float) (1.0 - std::exp (-twoPi * (12000.0 * std::exp2 (-3.5 * std::clamp ((double) damping, 0.0, 1.0))) / sampleRate));
            preDelaySamples = std::clamp ((int) (preDelaySeconds * sampleRate), 0, (int) preDelay.size() - 2);
        }

        void process (float inLeft, float inRight, float& outLeft, float& outRight) noexcept
        {
            // Pre-delay
            preDelay[(size_t) preDelayPos] = Dsp::flushTiny (0.5f * (inLeft + inRight));
            int readPos = preDelayPos - preDelaySamples;
            if (readPos < 0)
                readPos += (int) preDelay.size();
            float x = preDelay[(size_t) readPos];
            preDelayPos = (preDelayPos + 1) % (int) preDelay.size();

            // Input diffusion (Schroeder allpasses)
            for (size_t i = 0; i < diffusers.size(); ++i)
            {
                auto& d = diffusers[i];
                const float delayed = d[(size_t) diffuserPos[i]];
                const float v = x + 0.6f * delayed;
                d[(size_t) diffuserPos[i]] = Dsp::flushTiny (v);
                x = delayed - 0.6f * v;
                diffuserPos[i] = (diffuserPos[i] + 1) % (int) d.size();
            }

            float out[numLines];
            for (size_t i = 0; i < numLines; ++i)
            {
                int rp = linePos[i] - lengths[i];
                if (rp < 0)
                    rp += (int) lines[i].size();
                damp[i] = Dsp::flushTiny (damp[i] + dampCoeff * (lines[i][(size_t) rp] - damp[i]));
                out[i] = damp[i] * gains[i];
            }

            // 8-point fast Walsh-Hadamard transform, normalised (orthogonal)
            float h[numLines];
            std::copy (out, out + numLines, h);
            for (size_t len = 1; len < numLines; len <<= 1)
                for (size_t i = 0; i < numLines; i += len << 1)
                    for (size_t j = i; j < i + len; ++j)
                    {
                        const float a = h[j], b = h[j + len];
                        h[j] = a + b;
                        h[j + len] = a - b;
                    }
            const float norm = 0.35355339f; // 1 / sqrt(8)

            for (size_t i = 0; i < numLines; ++i)
            {
                // Mono feed (after pre-delay and diffusion); alternate signs decorrelate the sides.
                lines[i][(size_t) linePos[i]] = Dsp::flushTiny (h[i] * norm + ((i & 1) ? -0.4f : 0.4f) * x);
                linePos[i] = (linePos[i] + 1) % (int) lines[i].size();
            }

            outLeft = 0.5f * (out[0] + out[2] + out[4] + out[6]);
            outRight = 0.5f * (out[1] + out[3] + out[5] + out[7]);
        }

    private:
        static constexpr double lineMs[numLines] = { 29.3, 33.7, 37.9, 41.1, 45.7, 49.9, 53.3, 59.1 };
        static constexpr double diffuserMs[4] = { 4.7, 3.6, 12.7, 9.3 };

        double sampleRate = 44100.0;
        std::array<std::vector<float>, numLines> lines;
        std::array<std::vector<float>, 4> diffusers;
        std::vector<float> preDelay;
        std::array<int, numLines> linePos {}, lengths {};
        std::array<int, 4> diffuserPos {};
        std::array<float, numLines> gains {}, damp {};
        float dampCoeff = 0.5f;
        int preDelayPos = 0, preDelaySamples = 0;
    };

    //==============================================================================
    /**
        80s gated reverb: a dense, long reverb whose output is cut by a gate keyed from
        the dry input. A hit opens the gate, it stays open for Hold, then closes over
        Release, so a big room is chopped off abruptly.
    */
    class GatedReverb
    {
    public:
        void prepare (double newSampleRate)
        {
            sampleRate = newSampleRate;
            room.prepare (sampleRate);
            room.set (0.45f, 4.0f, 0.25f, 0.0f);
            envAttack = (float) std::exp (-1.0 / (0.0005 * sampleRate));
            envRelease = (float) std::exp (-1.0 / (0.03 * sampleRate));
            gateOpen = (float) (1.0 - std::exp (-1.0 / (0.001 * sampleRate)));
            reset();
        }

        void reset() noexcept
        {
            room.reset();
            envelope = gain = 0.0f;
            holdRemaining = 0;
        }

        void update (float size, float holdSeconds, float releaseSeconds, float thresholdDb) noexcept
        {
            room.set (0.2f + 0.6f * std::clamp (size, 0.0f, 1.0f), 4.0f, 0.25f, 0.0f);
            holdSamples = (int) (std::clamp (holdSeconds, 0.02f, 2.0f) * sampleRate);
            gateClose = (float) std::exp (-1.0 / (std::clamp (releaseSeconds, 0.002f, 1.0f) / 4.6 * sampleRate));
            threshold = std::pow (10.0f, std::clamp (thresholdDb, -80.0f, 0.0f) / 20.0f);
        }

        float getGateGain() const noexcept { return gain; }

        void process (float inLeft, float inRight, float& outLeft, float& outRight) noexcept
        {
            const float level = std::max (std::abs (inLeft), std::abs (inRight));
            envelope = level > envelope ? level + envAttack * (envelope - level) : level + envRelease * (envelope - level);
            if (envelope < 1.0e-9f)
                envelope = 0.0f;

            if (envelope > threshold)
                holdRemaining = holdSamples;               // (re)open and hold while the input is loud

            if (holdRemaining > 0)
            {
                --holdRemaining;
                gain += gateOpen * (1.0f - gain);
            }
            else
            {
                gain *= gateClose;
                if (gain < 1.0e-6f)
                    gain = 0.0f; // no denormals in the closed gate
            }

            float l, r;
            room.process (inLeft, inRight, l, r);
            outLeft = l * gain * 1.6f;
            outRight = r * gain * 1.6f;
        }

    private:
        double sampleRate = 44100.0;
        HallReverb room;
        float envAttack = 0.9f, envRelease = 0.999f, gateOpen = 0.1f, gateClose = 0.999f;
        float envelope = 0.0f, gain = 0.0f, threshold = 0.05f;
        int holdSamples = 10000, holdRemaining = 0;
    };
}
