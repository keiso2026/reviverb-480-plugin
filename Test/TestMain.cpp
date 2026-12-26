// Headless DSP sanity test for ReviVerb 480.
// Renders an impulse through the processor at 48 kHz and checks:
//  - Hall: -60 dB tail time follows Decay (0.5 s vs 3.0 s).
//  - Programs differ: Room / Plate / Ambience vs Hall.
//  - Shape: high Shape holds back the early density and swells later
//    (early RMS down, late/early ratio up) vs Shape 0.
//  - Random modulation (direct DSP, test hook): modulation-on render
//    differs measurably but subtly from modulation-off.
//  - Bass Decay: higher multiplier leaves more low-band energy late.
//  - Damping: higher Damping frequency leaves more HF in the tail.
//  - All renders finite and bounded; stereo decorrelated; bypass is
//    dry-only with no tail.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/ParameterSnapshot.h"
#include "../Source/Verb480Reverb.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
constexpr double sampleRate = 48000.0;
constexpr int impulseSample = 5120; // block 10

void setParam (RetroVerb480AudioProcessor& proc, const char* id, float plainValue)
{
    if (auto* param = proc.getValueTreeState().getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

struct RenderResult
{
    std::vector<float> left, right;
    double peak = 0.0;
    bool finite = true;
    double diffRms = 0.0, outRms = 0.0;

    double tailMinus60dB() const
    {
        const int win = 1200; // 25 ms
        std::vector<double> wins;
        for (int s = impulseSample; s + win <= (int) left.size(); s += win)
        {
            double sum = 0.0;
            for (int i = s; i < s + win; ++i)
                sum += 0.5 * ((double) left[(size_t) i] * left[(size_t) i]
                            + (double) right[(size_t) i] * right[(size_t) i]);
            wins.push_back (std::sqrt (sum / win));
        }
        double peakRms = 0.0; int peakIdx = 0;
        for (int i = 0; i < (int) wins.size(); ++i)
            if (wins[(size_t) i] > peakRms) { peakRms = wins[(size_t) i]; peakIdx = i; }
        const double thr = peakRms * 0.001;
        for (int i = peakIdx + 1; i < (int) wins.size(); ++i)
            if (wins[(size_t) i] < thr) return (i - peakIdx) * 0.025;
        return -1.0;
    }

    // RMS of the mono mix over [fromSec, toSec] relative to the impulse.
    double windowRms (double fromSec, double toSec) const
    {
        const int a = impulseSample + (int) (fromSec * sampleRate);
        const int b = std::min ((int) left.size(), impulseSample + (int) (toSec * sampleRate));
        if (b <= a) return 0.0;
        double sum = 0.0;
        for (int i = a; i < b; ++i)
        {
            const double m = 0.5 * ((double) left[(size_t) i] + (double) right[(size_t) i]);
            sum += m * m;
        }
        return std::sqrt (sum / (double) (b - a));
    }

    // RMS of the one-pole lowpassed (250 Hz) mono mix over a window.
    double lowBandWindowRms (double fromSec, double toSec) const
    {
        const double coeff = 1.0 - std::exp (-2.0 * 3.141592653589793 * 250.0 / sampleRate);
        double state = 0.0, sum = 0.0;
        const int a = impulseSample + (int) (fromSec * sampleRate);
        const int b = std::min ((int) left.size(), impulseSample + (int) (toSec * sampleRate));
        int count = 0;
        for (int i = impulseSample; i < b; ++i)
        {
            const double m = 0.5 * ((double) left[(size_t) i] + (double) right[(size_t) i]);
            state += coeff * (m - state);
            if (i >= a) { sum += state * state; ++count; }
        }
        return count > 0 ? std::sqrt (sum / count) : 0.0;
    }

    // High-frequency ratio in a window: RMS(first difference)/RMS(signal).
    double hfRatio (double fromSec, double toSec) const
    {
        const int a = impulseSample + (int) (fromSec * sampleRate);
        const int b = std::min ((int) left.size(), impulseSample + (int) (toSec * sampleRate));
        if (b <= a + 1) return 0.0;
        double sig = 0.0, diff = 0.0;
        for (int i = a; i < b; ++i)
        {
            const double m = 0.5 * ((double) left[(size_t) i] + (double) right[(size_t) i]);
            const double p = 0.5 * ((double) left[(size_t) (i - 1)] + (double) right[(size_t) (i - 1)]);
            sig += m * m;
            diff += (m - p) * (m - p);
        }
        return sig > 0.0 ? std::sqrt (diff) / std::sqrt (sig) : 0.0;
    }
};

double pairDiffRms (const RenderResult& a, const RenderResult& b)
{
    const size_t n = std::min (a.left.size(), b.left.size());
    if (n == 0) return 0.0;
    double sum = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        const double dl = (double) a.left[i] - b.left[i];
        const double dr = (double) a.right[i] - b.right[i];
        sum += 0.5 * (dl * dl + dr * dr);
    }
    return std::sqrt (sum / (double) n);
}

struct Settings
{
    int program = Verb480Reverb::Hall;
    float decay = 2.8f, shape = 0.0f, spread = 50.0f;
    float bassDecay = 1.0f, damping = 8000.0f;
    bool bypass = false;
};

RenderResult renderImpulse (const Settings& s, double seconds)
{
    RetroVerb480AudioProcessor proc;
    proc.prepareToPlay (sampleRate, 512);
    setParam (proc, RetroVerb480AudioProcessor::mixParameterID, 100.0f);
    setParam (proc, RetroVerb480AudioProcessor::preDelayParameterID, 0.0f);
    setParam (proc, RetroVerb480AudioProcessor::programParameterID, (float) s.program);
    setParam (proc, RetroVerb480AudioProcessor::decayParameterID, s.decay);
    setParam (proc, RetroVerb480AudioProcessor::shapeParameterID, s.shape);
    setParam (proc, RetroVerb480AudioProcessor::spreadParameterID, s.spread);
    setParam (proc, RetroVerb480AudioProcessor::bassDecayParameterID, s.bassDecay);
    setParam (proc, RetroVerb480AudioProcessor::dampingParameterID, s.damping);
    if (s.bypass)
        setParam (proc, RetroVerb480AudioProcessor::bypassParameterID, 1.0f);

    const int blockSize = 512;
    const int numBlocks = (int) (seconds * sampleRate / blockSize);
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    RenderResult result;
    result.left.reserve ((size_t) numBlocks * blockSize);
    result.right.reserve ((size_t) numBlocks * blockSize);
    double diffSum = 0.0, outSum = 0.0;
    long long total = 0;
    bool impulseDone = false;
    for (int b = 0; b < numBlocks; ++b)
    {
        buffer.clear();
        if (! impulseDone && b >= 10)
        {
            buffer.setSample (0, 0, 1.0f);
            buffer.setSample (1, 0, 1.0f);
            impulseDone = true;
        }
        proc.processBlock (buffer, midi);
        for (int n = 0; n < blockSize; ++n)
        {
            const float l = buffer.getSample (0, n);
            const float r = buffer.getSample (1, n);
            if (! std::isfinite (l) || ! std::isfinite (r)) result.finite = false;
            result.peak = std::max (result.peak, (double) std::max (std::abs (l), std::abs (r)));
            result.left.push_back (l);
            result.right.push_back (r);
            diffSum += (double) (l - r) * (l - r);
            outSum += 0.5 * ((double) l * l + (double) r * r);
            ++total;
        }
    }
    result.diffRms = std::sqrt (diffSum / (double) std::max<long long> (1, total));
    result.outRms  = std::sqrt (outSum  / (double) std::max<long long> (1, total));
    proc.releaseResources();
    return result;
}

// Direct-DSP render for the modulation comparisons.
// mode 0 = modulation off, 1 = static (same depth, walk frozen),
// 2 = live random modulation.
RenderResult renderDspDirect (int mode, double seconds)
{
    Verb480Reverb dsp;
    dsp.prepare (sampleRate);
    dsp.updateParameters (Verb480Reverb::Hall, 2.8f, 8000.0f, 1.0f, 80.0f, 0.0f, 50.0f, true);
    dsp.setModulationEnabled (mode != 0);
    dsp.setModulationStatic (mode == 1);
    RenderResult result;
    const int total = (int) (seconds * sampleRate);
    result.left.reserve ((size_t) total);
    result.right.reserve ((size_t) total);
    double outSum = 0.0;
    for (int i = 0; i < total; ++i)
    {
        float l = 0.0f, r = 0.0f;
        dsp.process (i == 0 ? 1.0f : 0.0f, l, r);
        if (! std::isfinite (l) || ! std::isfinite (r)) result.finite = false;
        result.peak = std::max (result.peak, (double) std::max (std::abs (l), std::abs (r)));
        result.left.push_back (l);
        result.right.push_back (r);
        outSum += 0.5 * ((double) l * l + (double) r * r);
    }
    result.outRms = std::sqrt (outSum / (double) total);
    return result;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    int failures = 0;
    auto check = [&failures] (bool ok, const char* what)
    {
        std::printf ("%s: %s\n", ok ? "PASS" : "FAIL", what);
        if (! ok) ++failures;
    };

    // --- Hall: tail follows Decay (Shape 0 = dense from the start) ---
    Settings base;
    Settings shortS = base; shortS.decay = 0.5f;
    Settings longS = base;  longS.decay = 3.0f;
    auto short_ = renderImpulse (shortS, 4.0);
    auto long_  = renderImpulse (longS, 9.0);
    const double shortTail = short_.tailMinus60dB();
    const double longTail  = long_.tailMinus60dB();
    std::printf ("Hall 0.5s: peak=%.3f tail-60dB=%.2fs finite=%d\n", short_.peak, shortTail, (int) short_.finite);
    std::printf ("Hall 3.0s: peak=%.3f tail-60dB=%.2fs diff/out=%.2f finite=%d\n",
                 long_.peak, longTail,
                 long_.outRms > 0.0 ? long_.diffRms / long_.outRms : 0.0, (int) long_.finite);
    check (short_.finite && long_.finite, "Hall renders finite (no NaN/inf)");
    check (short_.peak > 0.01 && short_.peak < 4.0 && long_.peak > 0.01 && long_.peak < 4.0,
           "Hall peaks audible and bounded");
    check (shortTail > 0.1 && shortTail < 1.8, "Decay 0.5 tail roughly 0.5 s");
    check (longTail > 1.5 && longTail < 6.0, "Decay 3.0 tail roughly 3 s");
    check (shortTail < longTail, "tail length follows Decay");
    check (long_.outRms > 0.0 && long_.diffRms > 0.5 * long_.outRms,
           "stereo output decorrelated (diff RMS > 0.5 x output RMS)");

    // --- Programs differ (Decay 2.8, Shape 0) ---
    Settings roomS = base; roomS.program = Verb480Reverb::Room;
    Settings plateS = base; plateS.program = Verb480Reverb::Plate;
    Settings ambS = base; ambS.program = Verb480Reverb::Ambience;
    auto hall6 = renderImpulse (base, 6.0);
    auto room = renderImpulse (roomS, 6.0);
    auto plate = renderImpulse (plateS, 6.0);
    auto amb = renderImpulse (ambS, 6.0);
    const double dRoom = pairDiffRms (hall6, room);
    const double dPlate = pairDiffRms (hall6, plate);
    const double dAmb = pairDiffRms (hall6, amb);
    std::printf ("Program diff vs Hall: Room=%.5f Plate=%.5f Ambience=%.5f (base outRms=%.5f)\n",
                 dRoom, dPlate, dAmb, hall6.outRms);
    check (room.finite && plate.finite && amb.finite, "all program renders finite");
    check (room.peak > 0.01 && plate.peak > 0.01 && amb.peak > 0.005, "all programs audible");
    check (dRoom > 0.3 * hall6.outRms, "Room differs from Hall (diff > 0.3 x out RMS)");
    check (dPlate > 0.3 * hall6.outRms, "Plate differs from Hall (diff > 0.3 x out RMS)");
    check (dAmb > 0.3 * hall6.outRms, "Ambience differs from Hall (diff > 0.3 x out RMS)");

    // --- Shape: high Shape holds back early density, swells later ---
    Settings lowShape = base;  lowShape.shape = 0.0f;  lowShape.spread = 20.0f;
    Settings highShape = base; highShape.shape = 90.0f; highShape.spread = 20.0f;
    auto lowR = renderImpulse (lowShape, 6.0);
    auto highR = renderImpulse (highShape, 6.0);
    const double lowEarly = lowR.windowRms (0.0, 0.15);
    const double highEarly = highR.windowRms (0.0, 0.15);
    const double lowLate = lowR.windowRms (0.9, 1.6);
    const double highLate = highR.windowRms (0.9, 1.6);
    const double lowRatio = lowEarly > 0.0 ? lowLate / lowEarly : 0.0;
    const double highRatio = highEarly > 0.0 ? highLate / highEarly : 0.0;
    std::printf ("Shape early RMS: low=%.5f high=%.5f | late RMS: low=%.5f high=%.5f | late/early: low=%.3f high=%.3f\n",
                 lowEarly, highEarly, lowLate, highLate, lowRatio, highRatio);
    check (lowR.finite && highR.finite, "Shape renders finite");
    check (highEarly < 0.6 * lowEarly, "high Shape reduces early density (early RMS < 0.6 x low Shape)");
    check (highRatio > 1.8 * lowRatio, "high Shape swells later (late/early ratio > 1.8 x low Shape)");

    // --- Random modulation: present but subtle (direct DSP) ---
    auto modOn = renderDspDirect (2, 6.0);
    auto modStatic = renderDspDirect (1, 6.0);
    auto modOff = renderDspDirect (0, 6.0);
    // Live vs static isolates the time-varying modulation (same
    // depth / same read centre). Live vs off would be dominated by
    // the static centre shift and reads ~0.83 at any depth.
    const double dMod = pairDiffRms (modStatic, modOn);
    const double modRatio = modStatic.outRms > 0.0 ? dMod / modStatic.outRms : 0.0;
    std::printf ("Random modulation diff (live vs static): %.5f (static outRms=%.5f, ratio=%.3f) on peak=%.3f finite=%d\n",
                 dMod, modStatic.outRms, modRatio, modOn.peak, (int) modOn.finite);
    check (modOn.finite && modStatic.finite && modOff.finite && modOn.peak > 0.01 && modOn.peak < 4.0,
           "modulation-on render finite, audible, bounded");
    check (modRatio > 0.03, "random modulation present (time-varying diff > 0.03 x out RMS)");
    check (modRatio < 0.8, "random modulation subtle (time-varying diff < 0.8 x out RMS, below the 224 full-Chorus level)");

    // --- Bass Decay direction (low-band late energy) ---
    Settings bassLow = base;  bassLow.bassDecay = 0.5f;
    Settings bassHigh = base; bassHigh.bassDecay = 2.0f;
    auto bL = renderImpulse (bassLow, 6.0);
    auto bH = renderImpulse (bassHigh, 6.0);
    const double lbLow = bL.lowBandWindowRms (2.5, 4.0);
    const double lbHigh = bH.lowBandWindowRms (2.5, 4.0);
    std::printf ("Bass Decay low-band late RMS (2.5-4.0s): x0.5=%.6f x2.0=%.6f\n", lbLow, lbHigh);
    check (bL.finite && bH.finite, "Bass Decay renders finite");
    check (lbHigh > 1.15 * lbLow, "higher Bass Decay leaves more low-band energy late (> 1.15 x)");

    // --- Damping direction (HF content of the tail) ---
    Settings dampLow = base;  dampLow.damping = 2000.0f;
    Settings dampHigh = base; dampHigh.damping = 16000.0f;
    auto dL = renderImpulse (dampLow, 6.0);
    auto dH = renderImpulse (dampHigh, 6.0);
    const double hfLow = dL.hfRatio (0.8, 2.0);
    const double hfHigh = dH.hfRatio (0.8, 2.0);
    std::printf ("Damping HF ratio (0.8-2.0s): 2kHz=%.4f 16kHz=%.4f\n", hfLow, hfHigh);
    check (dL.finite && dH.finite, "Damping renders finite");
    check (hfHigh > 1.2 * hfLow, "higher Damping frequency keeps more HF in the tail (> 1.2 x)");

    // --- Bypass: dry only, no tail ---
    Settings byS = base; byS.bypass = true;
    auto bypassed = renderImpulse (byS, 3.0);
    const double byTail = bypassed.tailMinus60dB();
    std::printf ("Bypass: peak=%.3f tail-60dB=%.2fs finite=%d\n", bypassed.peak, byTail, (int) bypassed.finite);
    check (bypassed.finite && bypassed.peak > 0.9 && bypassed.peak < 1.1, "bypass passes the dry impulse at unity");
    check (byTail >= 0.0 && byTail < 0.3, "bypass has no reverb tail");

    // --- Snapshot JSON round-trip (user preset / A/B serialisation) ---
    {
        rv480::ParameterSnapshot snap;
        snap.initialised = true;
        snap.values["program"] = 2.0f;
        snap.values["decay"] = 2.8f;
        snap.values["damping"] = 12345.0f;
        snap.values["mix"] = 100.0f;
        const auto roundTripped = rv480::snapshotFromJSONString (rv480::snapshotToJSONString (snap));
        check (roundTripped == snap, "snapshot JSON round-trip preserves all values");
        check (! rv480::snapshotFromJSONString ("").initialised,
               "empty JSON string yields an uninitialised snapshot");
    }

    // --- User preset file round-trip (self-cleaning test preset) ---
    {
        const juce::String testName = "__TestRoundTrip__";
        rv480::ParameterSnapshot snap;
        snap.initialised = true;
        snap.values["decay"] = 4.25f;
        snap.values["preDelay"] = 33.0f;
        check (rv480::saveUserPreset (testName, snap), "user preset file saves");
        check (rv480::userPresetExists (testName), "user preset file exists after save");
        rv480::ParameterSnapshot loaded;
        const bool okLoad = rv480::loadUserPreset (testName, loaded);
        check (okLoad && loaded == snap, "user preset file round-trip preserves all values");
        check (rv480::listUserPresetNames().contains (testName), "user preset appears in the name list");
        check (rv480::deleteUserPreset (testName) && ! rv480::userPresetExists (testName),
               "user preset file deletes");
        check (rv480::sanitiseUserPresetName ("a/b:c") == "a-b-c", "preset name sanitiser strips path characters");
    }

    // --- A/B capture / apply on a processor instance ---
    {
        RetroVerb480AudioProcessor proc;
        auto rawValue = [&proc] (const char* id)
        {
            return proc.getValueTreeState().getRawParameterValue (id)->load();
        };
        setParam (proc, RetroVerb480AudioProcessor::decayParameterID, 5.0f);
        setParam (proc, RetroVerb480AudioProcessor::dampingParameterID, 4000.0f);
        proc.setActiveABSlot (1); // A captured; B starts as a copy
        check (proc.getActiveABSlot() == 1, "A/B: active slot switches to B");
        check (std::abs (rawValue (RetroVerb480AudioProcessor::decayParameterID) - 5.0f) < 0.01f,
               "A/B: first switch to B keeps the current settings (copy)");
        setParam (proc, RetroVerb480AudioProcessor::decayParameterID, 1.0f);
        proc.setActiveABSlot (0); // B edits auto-kept; A applied
        check (std::abs (rawValue (RetroVerb480AudioProcessor::decayParameterID) - 5.0f) < 0.01f
               && std::abs (rawValue (RetroVerb480AudioProcessor::dampingParameterID) - 4000.0f) < 1.0f,
               "A/B: switching back restores A's settings");
        proc.setActiveABSlot (1);
        check (std::abs (rawValue (RetroVerb480AudioProcessor::decayParameterID) - 1.0f) < 0.01f,
               "A/B: B's edits were auto-kept while away");

        // A/B persists through the DAW state
        juce::MemoryBlock stateData;
        proc.getStateInformation (stateData);
        RetroVerb480AudioProcessor proc2;
        proc2.setStateInformation (stateData.getData(), (int) stateData.getSize());
        check (proc2.getActiveABSlot() == 1, "A/B: active slot survives state save/load");
        check (proc2.getABSlot (0).initialised
               && std::abs (proc2.getABSlot (0).values.at ("decay") - 5.0f) < 0.01f,
               "A/B: slot A snapshot survives state save/load");
        check (proc2.getABSlot (1).initialised
               && std::abs (proc2.getABSlot (1).values.at ("decay") - 1.0f) < 0.01f,
               "A/B: slot B snapshot survives state save/load");

        // v1.0.0-style state (APVTS only, no AB child) still loads
        RetroVerb480AudioProcessor proc3;
        auto plainState = proc3.getValueTreeState().copyState();
        std::unique_ptr<juce::XmlElement> plainXml (plainState.createXml());
        juce::MemoryBlock plainData;
        proc3.copyXmlToBinary (*plainXml, plainData);
        proc3.setStateInformation (plainData.getData(), (int) plainData.getSize());
        check (! proc3.getABSlot (0).initialised && ! proc3.getABSlot (1).initialised
               && proc3.getActiveABSlot() == 0,
               "state without A/B data loads with empty slots (v1.0.0 compatible)");
    }

    // --- A -> B copy button logic ---
    {
        RetroVerb480AudioProcessor proc;
        auto rawValue = [&proc] (const char* id)
        {
            return proc.getValueTreeState().getRawParameterValue (id)->load();
        };

        // Neither slot has been used yet: copying first seeds A from
        // the live settings, then copies that snapshot into B. The
        // active slot and live settings must not change.
        check (! proc.getABSlot (0).initialised && ! proc.getABSlot (1).initialised,
               "A->B copy: both slots start uninitialised");
        setParam (proc, RetroVerb480AudioProcessor::decayParameterID, 3.7f);
        setParam (proc, RetroVerb480AudioProcessor::shapeParameterID, 33.0f);
        proc.copyABSlotAToB();
        check (proc.getActiveABSlot() == 0
               && std::abs (rawValue (RetroVerb480AudioProcessor::decayParameterID) - 3.7f) < 0.01f,
               "A->B copy: uninitialised A seeds from live settings without switching or applying");
        check (proc.getABSlot (0).initialised && proc.getABSlot (1) == proc.getABSlot (0)
               && std::abs (proc.getABSlot (1).values.at ("decay") - 3.7f) < 0.01f
               && std::abs (proc.getABSlot (1).values.at ("shape") - 33.0f) < 0.01f,
               "A->B copy: B receives the seeded A snapshot");

        // While A is active, later live edits are captured into A by
        // the copy operation before B is overwritten.
        setParam (proc, RetroVerb480AudioProcessor::decayParameterID, 6.5f);
        proc.copyABSlotAToB();
        check (proc.getActiveABSlot() == 0
               && std::abs (proc.getABSlot (0).values.at ("decay") - 6.5f) < 0.01f
               && std::abs (proc.getABSlot (1).values.at ("decay") - 6.5f) < 0.01f,
               "A->B copy: active A is refreshed from live settings before copying");

        // Change the live settings, then switch to B: the copied B
        // snapshot (not the intervening live edit) is applied.
        setParam (proc, RetroVerb480AudioProcessor::decayParameterID, 1.25f);
        check (std::abs (proc.getABSlot (1).values.at ("decay") - 6.5f) < 0.01f,
               "A->B copy: editing after copying does not alter stored B");
        proc.setActiveABSlot (1);
        check (std::abs (rawValue (RetroVerb480AudioProcessor::decayParameterID) - 6.5f) < 0.01f,
               "A->B copy: switching to B applies the copied A values");

        // While B is active, copying uses the stored A snapshot and
        // leaves both the active slot and current live settings alone.
        setParam (proc, RetroVerb480AudioProcessor::decayParameterID, 0.8f);
        proc.copyABSlotAToB();
        check (proc.getActiveABSlot() == 1
               && std::abs (rawValue (RetroVerb480AudioProcessor::decayParameterID) - 0.8f) < 0.01f
               && std::abs (proc.getABSlot (1).values.at ("decay") - 1.25f) < 0.01f,
               "A->B copy: while B is active, stored A replaces B without changing live settings");

        // The copied B snapshot persists through the DAW state.
        juce::MemoryBlock stateData;
        proc.getStateInformation (stateData);
        RetroVerb480AudioProcessor proc2;
        proc2.setStateInformation (stateData.getData(), (int) stateData.getSize());
        check (proc2.getActiveABSlot() == 1
               && proc2.getABSlot (1).initialised
               && std::abs (proc2.getABSlot (1).values.at ("decay") - 1.25f) < 0.01f,
               "A->B copy: copied B snapshot survives state save/load");
    }

    // --- Editor sequences (v1.3.0 GUI + preset re-selection) ---
    // Driven through the editor's real menu path: the presenter
    // hook captures the PopupMenu the editor built and hands back
    // the result callback, exactly as showMenuAsync would. The
    // processor is pumped with processBlock so the preset-apply
    // poll runs, as in a DAW.
    {
        RetroVerb480AudioProcessor proc;
        proc.prepareToPlay (sampleRate, 512);
        std::unique_ptr<juce::AudioProcessorEditor> editorBase (proc.createEditor());
        auto* editor = dynamic_cast<RetroVerb480AudioProcessorEditor*> (editorBase.get());
        check (editor != nullptr, "editor: created");
        check (editor != nullptr && editor->getWidth() == 720 && editor->getHeight() == 420,
               "editor: window is 720x420 (mockup C)");

        auto rawValue = [&proc] (const char* id)
        {
            return proc.getValueTreeState().getRawParameterValue (id)->load();
        };
        auto pump = [&proc]
        {
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            for (int i = 0; i < 4; ++i)
            {
                buffer.clear();
                proc.processBlock (buffer, midi);
            }
        };

        std::function<void (int)> menuResult;
        int presenterCalls = 0;
        editor->setPresetMenuPresenter (
            [&menuResult, &presenterCalls] (juce::PopupMenu, std::function<void (int)> callback)
            {
                ++presenterCalls;
                menuResult = std::move (callback);
            });

        // Select Vocal Plate (menu id 6): values land after the poll.
        pump(); // settle lastPreset on the initial selector value
        editor->openPresetMenu();
        check (presenterCalls == 1 && editor->getPresetMenuOpenCount() == 1,
               "editor: preset menu opens (1st time)");
        menuResult (6);
        pump();
        check (std::abs (rawValue (RetroVerb480AudioProcessor::decayParameterID) - 2.4f) < 0.01f
               && (int) rawValue (RetroVerb480AudioProcessor::programParameterID) == 2,
               "editor: choosing Vocal Plate applies Decay 2.4 / Program Plate");

        // Edit a value, then re-select the SAME preset: the preset
        // values must come back (the v1.3.0 re-selection fix).
        setParam (proc, RetroVerb480AudioProcessor::decayParameterID, 5.0f);
        editor->openPresetMenu();
        check (presenterCalls == 2 && editor->getPresetMenuOpenCount() == 2,
               "editor: preset menu opens again (2nd time, no latch)");
        menuResult (6);
        pump();
        check (std::abs (rawValue (RetroVerb480AudioProcessor::decayParameterID) - 2.4f) < 0.01f,
               "editor: re-selecting the shown preset restores its values");

        // Open and dismiss (result 0): nothing changes.
        setParam (proc, RetroVerb480AudioProcessor::decayParameterID, 4.0f);
        editor->openPresetMenu();
        check (presenterCalls == 3 && editor->getPresetMenuOpenCount() == 3,
               "editor: preset menu opens again (3rd time)");
        menuResult (0);
        pump();
        check (std::abs (rawValue (RetroVerb480AudioProcessor::decayParameterID) - 4.0f) < 0.01f,
               "editor: dismissing the preset menu changes nothing");

        // Program menu: same button + own PopupMenu pattern.
        std::function<void (int)> programResult;
        editor->setProgramMenuPresenter (
            [&programResult] (juce::PopupMenu, std::function<void (int)> callback)
            {
                programResult = std::move (callback);
            });
        editor->openProgramMenu();
        programResult (2); // Room
        check ((int) rawValue (RetroVerb480AudioProcessor::programParameterID) == 1,
               "editor: choosing Room in the program menu sets Program");
        editor->openProgramMenu();
        check (editor->getProgramMenuOpenCount() == 2,
               "editor: program menu opens again (no latch)");
        programResult (0);
        check ((int) rawValue (RetroVerb480AudioProcessor::programParameterID) == 1,
               "editor: dismissing the program menu changes nothing");

        // A/B through the editor buttons: edits survive switching.
        juce::Button* buttonA = nullptr;
        juce::Button* buttonB = nullptr;
        for (auto* child : editor->getChildren())
            if (auto* button = dynamic_cast<juce::Button*> (child))
            {
                if (button->getButtonText() == "A") buttonA = button;
                if (button->getButtonText() == "B") buttonB = button;
            }
        check (buttonA != nullptr && buttonB != nullptr,
               "editor: A / B buttons present");
        // triggerClick posts a command message; run the dispatch
        // loop briefly so the click actually lands, as in a DAW.
        auto clickButton = [] (juce::Button* button)
        {
            button->triggerClick();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
        };
        setParam (proc, RetroVerb480AudioProcessor::decayParameterID, 6.0f);
        clickButton (buttonB);
        setParam (proc, RetroVerb480AudioProcessor::decayParameterID, 1.5f);
        clickButton (buttonA);
        check (std::abs (rawValue (RetroVerb480AudioProcessor::decayParameterID) - 6.0f) < 0.01f,
               "editor: A/B switch back restores A's edit");
        clickButton (buttonB);
        check (std::abs (rawValue (RetroVerb480AudioProcessor::decayParameterID) - 1.5f) < 0.01f,
               "editor: B's edit was auto-kept while away");

        proc.releaseResources();
    }

    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
