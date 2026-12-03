#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// Verb480Reverb - clean, full-bandwidth digital reverb in the style of
// a classic late-1970s/80s high-end hardware digital reverb (sonic
// model only; no affiliation, no trademark in the product name / GUI).
// Original implementation.
//
// Differences from the 224 sibling (by design):
//   - FULL BANDWIDTH: no input bandwidth limit, no grit / degradation.
//   - NO user modulation knob. The tank allpasses are modulated by a
//     smoothed RANDOM WALK (targets change slowly and randomly, the
//     current value glides towards them) at a fixed micro depth -
//     no periodic LFO, so there is no cyclic chorusing.
//   - Shape / Spread: the signature build-up shaping. An onset starts
//     a build-up envelope; Shape sets how much the early density is
//     held back (0 % = dense from the start, 100 % = tail swells in),
//     Spread sets the build-up duration (100 % = fast, ~50 ms;
//     0 % = slow, ~1 s). The envelope scales the tank feed and the
//     wet output while the tank itself keeps recirculating, so a
//     high Shape genuinely produces a swell, not just a fade-in of
//     an already-decaying tail.
//
// Structure (simplified high-density tank):
//   input -> tapped early-reflection line + 4 series diffusion
//   allpasses -> cross-coupled feedback tank whose first allpass in
//   each branch is randomly modulated. Damping is a one-pole lowpass
//   in each feedback path; Bass Decay scales the -60 dB time of the
//   low band (< ~250 Hz) only.
//
// Programs switch the tank tuning only (sizes, diffusion scaling,
// modulation scaling, ER/tank balance). User parameters untouched.
//   0 Hall     - base size, balanced
//   1 Room     - shortest lines, ER higher, tank lower
//   2 Plate    - shorter lines, diffusion boosted (dense)
//   3 Ambience - very short / sparse, low tank level (room air)
class Verb480Reverb
{
public:
    enum Program { Hall = 0, Room, Plate, Ambience, NumPrograms };

    void prepare (double sampleRate)
    {
        fs = sampleRate > 0.0 ? sampleRate : 44100.0;
        const double scale = fs / 29761.0;
        auto scaled = [scale] (double base)
        {
            return std::max (1, (int) std::lround (base * scale));
        };

        baseInAP1 = scaled (142);  baseInAP2 = scaled (107);
        baseInAP3 = scaled (379);  baseInAP4 = scaled (277);
        baseModAPA = scaled (672); baseDelayA1 = scaled (4453);
        baseApA = scaled (1800);   baseDelayA2 = scaled (3720);
        baseModAPB = scaled (908); baseDelayB1 = scaled (4217);
        baseApB = scaled (2656);   baseDelayB2 = scaled (3163);

        inAP1.prepare (baseInAP1); inAP2.prepare (baseInAP2);
        inAP3.prepare (baseInAP3); inAP4.prepare (baseInAP4);
        modAPA.prepare (baseModAPA); delayA1.prepare (baseDelayA1);
        apA.prepare (baseApA);       delayA2.prepare (baseDelayA2);
        modAPB.prepare (baseModAPB); delayB1.prepare (baseDelayB1);
        apB.prepare (baseApB);       delayB2.prepare (baseDelayB2);

        erLine.prepare ((int) std::ceil (1.2 * fs));
        // Fixed micro depth for the random modulation: about 6 base
        // samples (~10 samples at 48 kHz) - clearly subtler than the
        // 224's full Chorus (~48 samples at 48 kHz).
        maxModDepthSamples = (float) (6.0 * scale);
        reset();
        updateParameters (program, decaySeconds, dampingHz, bassDecay,
                          diffusionPercent, shapePercent, spreadPercent, true);
    }

    void reset()
    {
        inAP1.reset(); inAP2.reset(); inAP3.reset(); inAP4.reset();
        modAPA.reset(); delayA1.reset(); apA.reset(); delayA2.reset();
        modAPB.reset(); delayB1.reset(); apB.reset(); delayB2.reset();
        erLine.reset();
        dampStateA = dampStateB = 0.0f;
        bassStateA = bassStateB = 0.0f;
        feedbackA = feedbackB = 0.0f;
        rngState = 0x12345678u;
        modCurrentA = modCurrentB = 0.0f;
        modTargetA = nextRandomTarget();
        modTargetB = nextRandomTarget();
        modCountdownA = modCountdownB = (int) (0.4 * fs);
        buildActive = false;
        buildComplete = false;
        buildPhaseSeconds = 0.0;
        quietSeconds = 0.0;
        buildEnv = 1.0f;
    }

    // Called once per block from the processor (values already smoothed).
    void updateParameters (int newProgram, float newDecaySeconds, float newDampingHz,
                           float newBassDecay, float newDiffusionPercent,
                           float newShapePercent, float newSpreadPercent,
                           bool force = false)
    {
        const int clampedProgram = std::clamp (newProgram, 0, NumPrograms - 1);
        const bool programChanged = clampedProgram != program;
        program      = clampedProgram;
        decaySeconds = std::clamp (newDecaySeconds, 0.3f, 20.0f);
        dampingHz    = std::clamp (newDampingHz, 1000.0f, 20000.0f);
        bassDecay    = std::clamp (newBassDecay, 0.25f, 2.0f);
        diffusionPercent = std::clamp (newDiffusionPercent, 0.0f, 100.0f);
        shapePercent  = std::clamp (newShapePercent, 0.0f, 100.0f);
        spreadPercent = std::clamp (newSpreadPercent, 0.0f, 100.0f);

        if (programChanged || force)
            applyProgramTuning();

        const double loopTimeA = loopSamplesA / fs;
        const double loopTimeB = loopSamplesB / fs;
        gainA     = loopGain (loopTimeA, decaySeconds);
        gainB     = loopGain (loopTimeB, decaySeconds);
        gainBassA = loopGain (loopTimeA, decaySeconds * bassDecay);
        gainBassB = loopGain (loopTimeB, decaySeconds * bassDecay);

        dampCoeff = 1.0f - std::exp (-2.0f * pi * dampingHz / (float) fs);
        bassCoeff = 1.0f - std::exp (-2.0f * pi * 250.0f / (float) fs);

        const float diff = diffusionPercent / 100.0f;
        inGain1 = std::min ((0.30f + 0.45f * diff) * programDiffusionScale, 0.85f);
        inGain2 = std::min ((0.30f + 0.40f * diff) * programDiffusionScale, 0.85f);
        tankApGain = 0.35f + 0.30f * diff;

        modDepthSamples = modulationEnabled ? maxModDepthSamples * programModScale : 0.0f;

        // Spread: 100 % reaches max density fast (~50 ms),
        // 0 % spreads the build-up over ~1.0 s.
        buildDurationSeconds = 0.05 + (1.0 - spreadPercent / 100.0) * 0.95;
    }

    // Test hook: disable the internal random modulation entirely so a
    // test can diff modulation-on vs modulation-off renders.
    void setModulationEnabled (bool enabled)
    {
        modulationEnabled = enabled;
        modDepthSamples = enabled ? maxModDepthSamples * programModScale : 0.0f;
    }
    bool isModulationEnabled() const { return modulationEnabled; }

    // Test hook: keep the modulation depth (so the read-position
    // centre, length-1-depth, is identical) but freeze the random
    // walk at 0. Diffing a live render against a static one isolates
    // the TIME-VARYING part of the modulation; diffing against
    // modulation-off would mostly measure the static centre shift,
    // which decorrelates the tail at any depth.
    void setModulationStatic (bool shouldBeStatic) { modulationStatic = shouldBeStatic; }

    // One sample of the (mono-summed, pre-delayed) input in, stereo wet out.
    inline void process (float input, float& outL, float& outR)
    {
        updateBuildEnvelope (input);
        updateRandomModulation();

        erLine.push (input);
        float erL = 0.0f, erR = 0.0f;
        earlyReflections (erL, erR);

        // Tank feed is partly held back while the build-up envelope is
        // low, so density (not only level) grows with the envelope.
        const float feedGain = 0.25f + 0.75f * buildEnv;
        float diffused = input * feedGain;
        diffused = inAP1.process (diffused, inGain1);
        diffused = inAP2.process (diffused, inGain1);
        diffused = inAP3.process (diffused, inGain2);
        diffused = inAP4.process (diffused, inGain2);

        float tankL = tapsLeft();
        float tankR = tapsRight();

        const float modA = modDepthSamples * modCurrentA;
        const float modB = modDepthSamples * modCurrentB;

        float a = modAPA.processModulated (diffused + feedbackB, 0.7f, modA, modDepthSamples);
        a = delayA1.process (a);
        a = apA.process (a, tankApGain);
        a = delayA2.process (a);
        feedbackA = feedbackFilter (a, dampStateA, bassStateA, gainA, gainBassA);

        float b = modAPB.processModulated (diffused + feedbackA, 0.7f, modB, modDepthSamples);
        b = delayB1.process (b);
        b = apB.process (b, tankApGain);
        b = delayB2.process (b);
        feedbackB = feedbackFilter (b, dampStateB, bassStateB, gainB, gainBassB);

        outL = (erL * erLevel + tankL * tankLevel) * buildEnv;
        outR = (erR * erLevel + tankR * tankLevel) * buildEnv;
    }

private:
    static constexpr float pi = 3.14159265358979323846f;

    static float loopGain (double loopTimeSeconds, double decaySeconds)
    {
        return (float) std::pow (10.0, -3.0 * loopTimeSeconds / decaySeconds);
    }

    // Deterministic xorshift PRNG (fixed seed in reset(), so test
    // renders are reproducible). Returns a target in [-1, 1].
    float nextRandomTarget()
    {
        rngState ^= rngState << 13;
        rngState ^= rngState >> 17;
        rngState ^= rngState << 5;
        return (float) (rngState >> 8) / 8388608.0f - 1.0f; // [0,2) -> [-1,1)
    }

    void updateRandomModulation()
    {
        if (modulationStatic)
        {
            modCurrentA = 0.0f;
            modCurrentB = 0.0f;
            return;
        }
        // Glide towards the current target at ~2.5 Hz smoothing; pick a
        // new random target every 0.3-0.7 s (countdown randomised too).
        const float glide = 1.0f - std::exp (-2.0f * pi * 2.5f / (float) fs);
        modCurrentA += glide * (modTargetA - modCurrentA);
        modCurrentB += glide * (modTargetB - modCurrentB);
        if (--modCountdownA <= 0)
        {
            modTargetA = nextRandomTarget();
            modCountdownA = (int) ((0.3 + 0.4 * (0.5f + 0.5f * nextRandomTarget())) * fs);
        }
        if (--modCountdownB <= 0)
        {
            modTargetB = nextRandomTarget();
            modCountdownB = (int) ((0.3 + 0.4 * (0.5f + 0.5f * nextRandomTarget())) * fs);
        }
    }

    void updateBuildEnvelope (float input)
    {
        const float shapeAmt = shapePercent / 100.0f;
        const float inAbs = std::abs (input);
        if (! buildActive && inAbs > 0.005f)
        {
            buildActive = true;
            buildComplete = false;
            buildPhaseSeconds = 0.0;
            quietSeconds = 0.0;
        }
        if (buildActive && ! buildComplete)
        {
            buildPhaseSeconds += 1.0 / fs;
            const double p = std::clamp (buildPhaseSeconds / buildDurationSeconds, 0.0, 1.0);
            const float curve = (float) (p * p * (3.0 - 2.0 * p)); // smoothstep
            buildEnv = 1.0f - shapeAmt * (1.0f - curve);
            if (p >= 1.0)
            {
                buildComplete = true;
                buildEnv = 1.0f;
            }
        }
        else if (buildComplete)
        {
            buildEnv = 1.0f;
            // Re-arm after the input has been quiet for a while, so the
            // next onset gets its own build-up.
            if (inAbs < 0.001f)
            {
                quietSeconds += 1.0 / fs;
                if (quietSeconds > 0.75)
                {
                    buildActive = false;
                    buildComplete = false;
                    quietSeconds = 0.0;
                }
            }
            else
                quietSeconds = 0.0;
        }
        else
        {
            // Idle, waiting for an onset: hold the shaped start level.
            buildEnv = 1.0f - shapeAmt;
        }
    }

    void applyProgramTuning()
    {
        float sizeScale = 1.0f;
        switch (program)
        {
            case Hall:     sizeScale = 1.00f; programDiffusionScale = 1.00f;
                           programModScale = 1.00f; erLevel = 0.38f; tankLevel = 1.00f; break;
            case Room:     sizeScale = 0.55f; programDiffusionScale = 0.90f;
                           programModScale = 0.80f; erLevel = 0.55f; tankLevel = 0.90f; break;
            case Plate:    sizeScale = 0.70f; programDiffusionScale = 1.12f;
                           programModScale = 0.80f; erLevel = 0.35f; tankLevel = 1.05f; break;
            case Ambience: sizeScale = 0.38f; programDiffusionScale = 0.80f;
                           programModScale = 0.60f; erLevel = 0.60f; tankLevel = 0.65f; break;
            default: break;
        }
        auto scaledLen = [sizeScale] (int base)
        {
            return std::max (8, (int) std::lround (base * sizeScale));
        };
        inAP1.line.setEffectiveLength (scaledLen (baseInAP1));
        inAP2.line.setEffectiveLength (scaledLen (baseInAP2));
        inAP3.line.setEffectiveLength (scaledLen (baseInAP3));
        inAP4.line.setEffectiveLength (scaledLen (baseInAP4));
        modAPA.line.setEffectiveLength (scaledLen (baseModAPA));
        delayA1.setEffectiveLength (scaledLen (baseDelayA1));
        apA.line.setEffectiveLength (scaledLen (baseApA));
        delayA2.setEffectiveLength (scaledLen (baseDelayA2));
        modAPB.line.setEffectiveLength (scaledLen (baseModAPB));
        delayB1.setEffectiveLength (scaledLen (baseDelayB1));
        apB.line.setEffectiveLength (scaledLen (baseApB));
        delayB2.setEffectiveLength (scaledLen (baseDelayB2));
        loopSamplesA = scaledLen (baseModAPA + baseDelayA1 + baseApA + baseDelayA2);
        loopSamplesB = scaledLen (baseModAPB + baseDelayB1 + baseApB + baseDelayB2);
    }

    float feedbackFilter (float x, float& dampState, float& bassState,
                          float gain, float gainBass) const
    {
        dampState += dampCoeff * (x - dampState);
        const float damped = dampState;
        bassState += bassCoeff * (damped - bassState);
        const float low  = bassState;
        const float high = damped - low;
        return low * gainBass + high * gain;
    }

    struct DelayLine
    {
        void prepare (int lengthSamples)
        {
            len = std::max (1, lengthSamples);
            effLen = len;
            buffer.assign ((size_t) len + 4, 0.0f);
            writePos = 0;
        }
        void setEffectiveLength (int newLength) { effLen = std::clamp (newLength, 1, len); }
        void reset() { std::fill (buffer.begin(), buffer.end(), 0.0f); }
        int length() const { return effLen; }
        inline void push (float x)
        {
            buffer[(size_t) writePos] = x;
            writePos = (writePos + 1) % len;
        }
        inline float read (float d) const
        {
            const int d0 = (int) std::floor (d);
            const float frac = d - (float) d0;
            const float s0 = readInt (d0);
            if (frac <= 0.0f) return s0;
            return s0 + frac * (readInt (d0 + 1) - s0);
        }
        inline float readInt (int d) const
        {
            int idx = (writePos - 1 - d) % len;
            if (idx < 0) idx += len;
            return buffer[(size_t) idx];
        }
        inline float tap (float fraction) const
        {
            return readInt ((int) ((float) effLen * fraction));
        }
        inline float process (float x)
        {
            const float out = readInt (effLen - 1);
            push (x);
            return out;
        }
        std::vector<float> buffer;
        int len = 1;
        int effLen = 1;
        int writePos = 0;
    };

    struct Allpass
    {
        void prepare (int lengthSamples) { line.prepare (lengthSamples); }
        void reset() { line.reset(); }
        inline float process (float x, float g)
        {
            const float delayed = line.readInt (line.length() - 1);
            const float y = g * x + delayed;
            line.push (x - g * y);
            return y;
        }
        inline float processModulated (float x, float g, float modSamples, float depthSamples)
        {
            // Centre the sweep inside the line (base = length-1-depth)
            // so both halves of the random walk move the read position.
            const float centre = (float) line.length() - 1.0f - depthSamples;
            const float d = std::clamp (centre + modSamples,
                                        1.0f, (float) line.length() - 1.0f);
            const float delayed = line.read (d);
            const float y = g * x + delayed;
            line.push (x - g * y);
            return y;
        }
        DelayLine line;
    };

    void earlyReflections (float& erL, float& erR) const
    {
        static constexpr float tapMsL[] = { 7.0f, 13.0f, 21.0f, 31.0f, 43.0f, 59.0f, 79.0f, 103.0f };
        static constexpr float tapMsR[] = { 9.0f, 17.0f, 25.0f, 37.0f, 51.0f, 67.0f, 89.0f, 113.0f };
        static constexpr float tapGain[] = { 0.55f, 0.48f, 0.42f, 0.36f, 0.30f, 0.25f, 0.20f, 0.16f };
        const float spread = std::clamp (decaySeconds, 0.1f, 1.0f);
        erL = 0.0f; erR = 0.0f;
        for (int i = 0; i < 8; ++i)
        {
            erL += tapGain[i] * erLine.read ((float) (tapMsL[i] * spread / 1000.0 * fs));
            erR += tapGain[i] * erLine.read ((float) (tapMsR[i] * spread / 1000.0 * fs));
        }
        erL *= 0.5f;
        erR *= 0.5f;
    }

    float tapsLeft() const
    {
        float acc = 0.0f;
        acc += 0.6f * delayA1.tap (0.06f);
        acc += 0.6f * delayA1.tap (0.62f);
        acc -= 0.6f * delayA2.tap (0.28f);
        acc += 0.6f * delayB1.tap (0.34f);
        acc -= 0.6f * delayB1.tap (0.86f);
        acc += 0.6f * delayB2.tap (0.52f);
        return acc * 0.30f;
    }
    float tapsRight() const
    {
        float acc = 0.0f;
        acc += 0.6f * delayB1.tap (0.06f);
        acc += 0.6f * delayB1.tap (0.62f);
        acc -= 0.6f * delayB2.tap (0.28f);
        acc += 0.6f * delayA1.tap (0.34f);
        acc -= 0.6f * delayA1.tap (0.86f);
        acc += 0.6f * delayA2.tap (0.52f);
        return acc * 0.30f;
    }

    double fs = 44100.0;
    int program = Hall;
    float decaySeconds = 2.8f, dampingHz = 8000.0f, bassDecay = 1.0f;
    float diffusionPercent = 80.0f, shapePercent = 50.0f, spreadPercent = 50.0f;
    float gainA = 0.5f, gainB = 0.5f, gainBassA = 0.5f, gainBassB = 0.5f;
    float dampCoeff = 0.5f, bassCoeff = 0.03f;
    float inGain1 = 0.7f, inGain2 = 0.65f, tankApGain = 0.55f;
    float erLevel = 0.38f, tankLevel = 1.0f;
    float programDiffusionScale = 1.0f, programModScale = 1.0f;
    int loopSamplesA = 10645, loopSamplesB = 10944;
    int baseInAP1 = 142, baseInAP2 = 107, baseInAP3 = 379, baseInAP4 = 277;
    int baseModAPA = 672, baseDelayA1 = 4453, baseApA = 1800, baseDelayA2 = 3720;
    int baseModAPB = 908, baseDelayB1 = 4217, baseApB = 2656, baseDelayB2 = 3163;
    float maxModDepthSamples = 14.0f, modDepthSamples = 5.0f;
    bool modulationEnabled = true;
    bool modulationStatic = false;

    Allpass inAP1, inAP2, inAP3, inAP4;
    Allpass modAPA, apA, modAPB, apB;
    DelayLine delayA1, delayA2, delayB1, delayB2;
    DelayLine erLine;

    float dampStateA = 0.0f, dampStateB = 0.0f;
    float bassStateA = 0.0f, bassStateB = 0.0f;
    float feedbackA = 0.0f, feedbackB = 0.0f;

    // Random modulation state (smoothed random walk, per branch).
    std::uint32_t rngState = 0x12345678u;
    float modCurrentA = 0.0f, modCurrentB = 0.0f;
    float modTargetA = 0.0f, modTargetB = 0.0f;
    int modCountdownA = 1000, modCountdownB = 1000;

    // Shape / Spread build-up envelope state.
    bool buildActive = false, buildComplete = false;
    double buildPhaseSeconds = 0.0, quietSeconds = 0.0;
    double buildDurationSeconds = 0.525;
    float buildEnv = 1.0f;
};
