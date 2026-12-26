#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::NormalisableRange<float> makeLogRange (float minValue, float maxValue, float interval)
{
    return juce::NormalisableRange<float> (
        minValue, maxValue,
        [] (float start, float end, float norm)
        {
            return start * std::pow (end / start, norm);
        },
        [] (float start, float end, float value)
        {
            return std::log (value / start) / std::log (end / start);
        },
        [minValue, maxValue] (float, float, float value)
        {
            return juce::jlimit (minValue, maxValue, value);
        });
}
} // namespace

RetroVerb480AudioProcessor::RetroVerb480AudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    bypassParameter    = apvts.getRawParameterValue (bypassParameterID);
    programParameter   = apvts.getRawParameterValue (programParameterID);
    decayParameter     = apvts.getRawParameterValue (decayParameterID);
    shapeParameter     = apvts.getRawParameterValue (shapeParameterID);
    spreadParameter    = apvts.getRawParameterValue (spreadParameterID);
    preDelayParameter  = apvts.getRawParameterValue (preDelayParameterID);
    bassDecayParameter = apvts.getRawParameterValue (bassDecayParameterID);
    dampingParameter   = apvts.getRawParameterValue (dampingParameterID);
    diffusionParameter = apvts.getRawParameterValue (diffusionParameterID);
    mixParameter       = apvts.getRawParameterValue (mixParameterID);
    outputParameter    = apvts.getRawParameterValue (outputParameterID);
    presetParameter    = apvts.getRawParameterValue (presetParameterID);
}
RetroVerb480AudioProcessor::~RetroVerb480AudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout RetroVerb480AudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { bypassParameterID, 1 }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { programParameterID, 1 }, "Program",
        juce::StringArray { "Hall", "Room", "Plate", "Ambience" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { decayParameterID, 1 }, "Decay",
        makeLogRange (0.3f, 20.0f, 0.01f), 2.8f,
        juce::AudioParameterFloatAttributes().withLabel ("s")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " s"; })));
    auto percentAttributes = juce::AudioParameterFloatAttributes().withLabel ("%")
        .withStringFromValueFunction ([] (float v, int) { return juce::String ((int) std::lround (v)) + " %"; });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { shapeParameterID, 1 }, "Shape",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 50.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { spreadParameterID, 1 }, "Spread",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 50.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { preDelayParameterID, 1 }, "Pre-Delay",
        juce::NormalisableRange<float> (0.0f, 250.0f, 0.1f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " ms"; })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { bassDecayParameterID, 1 }, "Bass Decay",
        juce::NormalisableRange<float> (0.25f, 2.0f, 0.01f), 1.0f,
        juce::AudioParameterFloatAttributes().withLabel ("x")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " x"; })));
    auto hzAttributes = juce::AudioParameterFloatAttributes().withLabel ("Hz")
        .withStringFromValueFunction ([] (float v, int)
        {
            return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz"
                                : juce::String ((int) std::lround (v)) + " Hz";
        });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { dampingParameterID, 1 }, "Damping",
        makeLogRange (1000.0f, 20000.0f, 10.0f), 8000.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { diffusionParameterID, 1 }, "Diffusion",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 80.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { mixParameterID, 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f, percentAttributes));
    auto outRange = juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f);
    outRange.setSkewForCentre (0.0f);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { outputParameterID, 1 }, "Output", outRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; })));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { presetParameterID, 1 }, "Preset",
        juce::StringArray { "Init", "Vocal Hall", "Studio Room", "Bright Plate", "Ambience",
                            "Vocal Plate", "Snare Plate", "Fat Plate", "Large Church", "Jazz Hall",
                            "Music Club", "Wood Room", "Small & Bright", "Large Ambience", "Parking Hall" }, 0));
    return layout;
}

void RetroVerb480AudioProcessor::setParameterValue (const char* parameterID, float plainValue)
{
    if (auto* param = apvts.getParameter (parameterID))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

//==============================================================================
// Parameter snapshots: every parameter except the preset selector.
// Used by the user presets and the A/B slots. Message thread only
// (applying goes through setValueNotifyingHost).

namespace
{
const char* const snapshotParameterIDs[] = {
    RetroVerb480AudioProcessor::bypassParameterID,
    RetroVerb480AudioProcessor::programParameterID,
    RetroVerb480AudioProcessor::decayParameterID,
    RetroVerb480AudioProcessor::shapeParameterID,
    RetroVerb480AudioProcessor::spreadParameterID,
    RetroVerb480AudioProcessor::preDelayParameterID,
    RetroVerb480AudioProcessor::bassDecayParameterID,
    RetroVerb480AudioProcessor::dampingParameterID,
    RetroVerb480AudioProcessor::diffusionParameterID,
    RetroVerb480AudioProcessor::mixParameterID,
    RetroVerb480AudioProcessor::outputParameterID,
};
} // namespace

rv480::ParameterSnapshot RetroVerb480AudioProcessor::captureParameterSnapshot()
{
    rv480::ParameterSnapshot snapshot;
    snapshot.initialised = true;
    for (auto* id : snapshotParameterIDs)
        if (auto* raw = apvts.getRawParameterValue (id))
            snapshot.values[id] = raw->load();
    return snapshot;
}

void RetroVerb480AudioProcessor::applyParameterSnapshot (const rv480::ParameterSnapshot& snapshot)
{
    if (! snapshot.initialised)
        return;
    for (auto* id : snapshotParameterIDs)
    {
        const auto it = snapshot.values.find (id);
        if (it != snapshot.values.end())
            setParameterValue (id, it->second);
    }
}

//==============================================================================
// A/B comparison

void RetroVerb480AudioProcessor::setActiveABSlot (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == activeABSlot)
        return;

    // Auto-keep: the edits made while this slot was active are
    // captured into the outgoing slot before switching.
    auto current = captureParameterSnapshot();
    (activeABSlot == 0 ? abSlotA : abSlotB) = current;
    activeABSlot = slot;

    auto& incoming = (slot == 0 ? abSlotA : abSlotB);
    if (! incoming.initialised)
        incoming = current; // first visit: B starts as a copy of A
    else
        applyParameterSnapshot (incoming);
}

void RetroVerb480AudioProcessor::copyABSlotAToB()
{
    // Copying is a slot-only operation: it never applies a snapshot,
    // switches the active slot, or changes the live parameters. If A
    // is active, its stored snapshot is first refreshed from the live
    // settings (the same capture used when switching away from A).
    // The same refresh also seeds A when neither slot has been used
    // yet, so B always ends up holding what A currently shows.
    if (activeABSlot == 0 || ! abSlotA.initialised)
        abSlotA = captureParameterSnapshot();

    abSlotB = abSlotA;
}

//==============================================================================
// User presets (file IO on the message thread; see ParameterSnapshot.h)

bool RetroVerb480AudioProcessor::saveUserPreset (const juce::String& name)
{
    return rv480::saveUserPreset (name, captureParameterSnapshot());
}

bool RetroVerb480AudioProcessor::loadUserPreset (const juce::String& name)
{
    rv480::ParameterSnapshot snapshot;
    if (! rv480::loadUserPreset (name, snapshot))
        return false;
    applyParameterSnapshot (snapshot);
    return true;
}

void RetroVerb480AudioProcessor::applyPresetIfChanged()
{
    const int preset = (int) presetParameter->load();
    if (lastPreset < 0) { lastPreset = preset; pendingPresetReapply.exchange (-1); return; }
    // An explicit re-apply request for the current preset (the
    // editor's menu re-selection) applies it even though the
    // preset parameter value itself did not change. A request for
    // any other index is stale (the parameter moved on) and is
    // dropped; the normal change path below handles that case,
    // so a preset is still applied exactly once per change.
    const bool reapply = pendingPresetReapply.exchange (-1) == preset;
    if (preset == lastPreset && ! reapply) return;
    lastPreset = preset;
    switch (preset)
    {
        case 0: // Init: reset everything to the defaults
            setParameterValue (programParameterID, (float) Verb480Reverb::Hall);
            setParameterValue (decayParameterID, 2.8f);
            setParameterValue (shapeParameterID, 50.0f);
            setParameterValue (spreadParameterID, 50.0f);
            setParameterValue (preDelayParameterID, 20.0f);
            setParameterValue (bassDecayParameterID, 1.0f);
            setParameterValue (dampingParameterID, 8000.0f);
            setParameterValue (diffusionParameterID, 80.0f);
            setParameterValue (mixParameterID, 100.0f);
            setParameterValue (outputParameterID, 0.0f);
            break;
        case 1: // Vocal Hall
            setParameterValue (programParameterID, (float) Verb480Reverb::Hall);
            setParameterValue (decayParameterID, 3.2f);
            setParameterValue (shapeParameterID, 50.0f);
            break;
        case 2: // Studio Room
            setParameterValue (programParameterID, (float) Verb480Reverb::Room);
            setParameterValue (decayParameterID, 1.2f);
            break;
        case 3: // Bright Plate
            setParameterValue (programParameterID, (float) Verb480Reverb::Plate);
            setParameterValue (decayParameterID, 2.5f);
            setParameterValue (dampingParameterID, 16000.0f);
            break;
        case 4: // Ambience
            setParameterValue (programParameterID, (float) Verb480Reverb::Ambience);
            setParameterValue (decayParameterID, 0.6f);
            break;
        case 5: // Vocal Plate
            setParameterValue (programParameterID, (float) Verb480Reverb::Plate);
            setParameterValue (decayParameterID, 2.4f);
            setParameterValue (shapeParameterID, 35.0f);
            setParameterValue (spreadParameterID, 45.0f);
            setParameterValue (preDelayParameterID, 30.0f);
            setParameterValue (bassDecayParameterID, 0.85f);
            setParameterValue (dampingParameterID, 12000.0f);
            setParameterValue (diffusionParameterID, 75.0f);
            break;
        case 6: // Snare Plate
            setParameterValue (programParameterID, (float) Verb480Reverb::Plate);
            setParameterValue (decayParameterID, 1.3f);
            setParameterValue (shapeParameterID, 20.0f);
            setParameterValue (spreadParameterID, 30.0f);
            setParameterValue (preDelayParameterID, 10.0f);
            setParameterValue (bassDecayParameterID, 0.7f);
            setParameterValue (dampingParameterID, 16000.0f);
            setParameterValue (diffusionParameterID, 70.0f);
            break;
        case 7: // Fat Plate
            setParameterValue (programParameterID, (float) Verb480Reverb::Plate);
            setParameterValue (decayParameterID, 3.2f);
            setParameterValue (shapeParameterID, 45.0f);
            setParameterValue (spreadParameterID, 55.0f);
            setParameterValue (preDelayParameterID, 20.0f);
            setParameterValue (bassDecayParameterID, 1.35f);
            setParameterValue (dampingParameterID, 6500.0f);
            setParameterValue (diffusionParameterID, 85.0f);
            break;
        case 8: // Large Church
            setParameterValue (programParameterID, (float) Verb480Reverb::Hall);
            setParameterValue (decayParameterID, 7.0f);
            setParameterValue (shapeParameterID, 70.0f);
            setParameterValue (spreadParameterID, 75.0f);
            setParameterValue (preDelayParameterID, 40.0f);
            setParameterValue (bassDecayParameterID, 1.5f);
            setParameterValue (dampingParameterID, 5500.0f);
            setParameterValue (diffusionParameterID, 90.0f);
            break;
        case 9: // Jazz Hall
            setParameterValue (programParameterID, (float) Verb480Reverb::Hall);
            setParameterValue (decayParameterID, 3.6f);
            setParameterValue (shapeParameterID, 55.0f);
            setParameterValue (spreadParameterID, 55.0f);
            setParameterValue (preDelayParameterID, 25.0f);
            setParameterValue (bassDecayParameterID, 1.1f);
            setParameterValue (dampingParameterID, 6000.0f);
            setParameterValue (diffusionParameterID, 85.0f);
            break;
        case 10: // Music Club
            setParameterValue (programParameterID, (float) Verb480Reverb::Room);
            setParameterValue (decayParameterID, 1.7f);
            setParameterValue (shapeParameterID, 30.0f);
            setParameterValue (spreadParameterID, 40.0f);
            setParameterValue (preDelayParameterID, 15.0f);
            setParameterValue (bassDecayParameterID, 1.0f);
            setParameterValue (dampingParameterID, 7000.0f);
            setParameterValue (diffusionParameterID, 75.0f);
            break;
        case 11: // Wood Room
            setParameterValue (programParameterID, (float) Verb480Reverb::Room);
            setParameterValue (decayParameterID, 1.0f);
            setParameterValue (shapeParameterID, 25.0f);
            setParameterValue (spreadParameterID, 35.0f);
            setParameterValue (preDelayParameterID, 10.0f);
            setParameterValue (bassDecayParameterID, 1.15f);
            setParameterValue (dampingParameterID, 4500.0f);
            setParameterValue (diffusionParameterID, 70.0f);
            break;
        case 12: // Small & Bright
            setParameterValue (programParameterID, (float) Verb480Reverb::Room);
            setParameterValue (decayParameterID, 0.85f);
            setParameterValue (shapeParameterID, 20.0f);
            setParameterValue (spreadParameterID, 30.0f);
            setParameterValue (preDelayParameterID, 5.0f);
            setParameterValue (bassDecayParameterID, 0.75f);
            setParameterValue (dampingParameterID, 17000.0f);
            setParameterValue (diffusionParameterID, 65.0f);
            break;
        case 13: // Large Ambience
            setParameterValue (programParameterID, (float) Verb480Reverb::Ambience);
            setParameterValue (decayParameterID, 1.8f);
            setParameterValue (shapeParameterID, 40.0f);
            setParameterValue (spreadParameterID, 50.0f);
            setParameterValue (preDelayParameterID, 15.0f);
            setParameterValue (bassDecayParameterID, 1.0f);
            setParameterValue (dampingParameterID, 9000.0f);
            setParameterValue (diffusionParameterID, 85.0f);
            break;
        case 14: // Parking Hall
            setParameterValue (programParameterID, (float) Verb480Reverb::Hall);
            setParameterValue (decayParameterID, 4.8f);
            setParameterValue (shapeParameterID, 60.0f);
            setParameterValue (spreadParameterID, 65.0f);
            setParameterValue (preDelayParameterID, 20.0f);
            setParameterValue (bassDecayParameterID, 1.2f);
            setParameterValue (dampingParameterID, 8000.0f);
            setParameterValue (diffusionParameterID, 55.0f);
            break;
        default:
            break;
    }
}

void RetroVerb480AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    reverb.prepare (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 1 };
    const int maxPreDelaySamples = (int) std::ceil (0.25 * sampleRate);
    preDelayLine.setMaximumDelayInSamples (maxPreDelaySamples);
    preDelayLine.prepare (spec);
    preDelayLine.reset();
    preDelayLine.setDelay ((float) (preDelayParameter->load() / 1000.0 * sampleRate));

    // v1.1 fix: DSP parameter smoothing lengthened 50 ms -> 120 ms
    // (fast knob moves used to produce a brief smeared artefact).
    smoothedDecay.reset (sampleRate, 0.12);
    smoothedDamping.reset (sampleRate, 0.12);
    smoothedBassDecay.reset (sampleRate, 0.12);
    smoothedDiffusion.reset (sampleRate, 0.12);
    smoothedShape.reset (sampleRate, 0.12);
    smoothedSpread.reset (sampleRate, 0.12);
    smoothedMix.reset (sampleRate, 0.02);
    smoothedOutputGain.reset (sampleRate, 0.02);
    smoothedBypassGain.reset (sampleRate, 0.04);
    // Pre-Delay: no time smoothing any more; the dual-tap crossfade
    // state starts parked on the current value.
    preDelayActiveMs = preDelayFadeFromMs = preDelayFadeToMs = preDelayParameter->load();
    preDelayFading = false;
    preDelayFadePos = 0;
    preDelayLine.setDelay ((float) (preDelayActiveMs / 1000.0 * sampleRate));
    // Program wet fade starts idle on the current program.
    dspProgram = pendingProgram = (int) programParameter->load();
    wetFadePhase = 0;
    wetFadeGain = 1.0f;
    smoothedDecay.setCurrentAndTargetValue (decayParameter->load());
    smoothedDamping.setCurrentAndTargetValue (dampingParameter->load());
    smoothedBassDecay.setCurrentAndTargetValue (bassDecayParameter->load());
    smoothedDiffusion.setCurrentAndTargetValue (diffusionParameter->load());
    smoothedShape.setCurrentAndTargetValue (shapeParameter->load());
    smoothedSpread.setCurrentAndTargetValue (spreadParameter->load());
    smoothedMix.setCurrentAndTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setCurrentAndTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);
    reverb.updateParameters (dspProgram, decayParameter->load(),
                             dampingParameter->load(), bassDecayParameter->load(),
                             diffusionParameter->load(), shapeParameter->load(),
                             spreadParameter->load());
    lastPreset = -1;
    setLatencySamples (0);
}

void RetroVerb480AudioProcessor::releaseResources() {}

bool RetroVerb480AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    const bool inOk  = in  == juce::AudioChannelSet::mono() || in  == juce::AudioChannelSet::stereo();
    const bool outOk = out == juce::AudioChannelSet::stereo();
    return inOk && outOk;
}

double RetroVerb480AudioProcessor::getTailLengthSeconds() const
{
    return (double) decayParameter->load() + (double) preDelayParameter->load() / 1000.0 + 0.05;
}

void RetroVerb480AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    applyPresetIfChanged();

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    if (numIn < 1 || numOut < 2) return;

    smoothedDecay.setTargetValue (decayParameter->load());
    smoothedDamping.setTargetValue (dampingParameter->load());
    smoothedBassDecay.setTargetValue (bassDecayParameter->load());
    smoothedDiffusion.setTargetValue (diffusionParameter->load());
    smoothedShape.setTargetValue (shapeParameter->load());
    smoothedSpread.setTargetValue (spreadParameter->load());
    smoothedDecay.skip (numSamples);
    smoothedDamping.skip (numSamples);
    smoothedBassDecay.skip (numSamples);
    smoothedDiffusion.skip (numSamples);
    smoothedShape.skip (numSamples);
    smoothedSpread.skip (numSamples);
    reverb.updateParameters (dspProgram,
                             smoothedDecay.getCurrentValue(),
                             smoothedDamping.getCurrentValue(),
                             smoothedBassDecay.getCurrentValue(),
                             smoothedDiffusion.getCurrentValue(),
                             smoothedShape.getCurrentValue(),
                             smoothedSpread.getCurrentValue());

    // Program change -> wet fade (v1.1 fix): dip the wet signal,
    // switch the tank tuning at the bottom, fade back in. If the
    // user flips back to the loaded program mid-fade-out, just fade
    // back in without switching.
    {
        const int targetProgram = (int) programParameter->load();
        if (wetFadePhase == 0 && targetProgram != dspProgram)
        {
            pendingProgram = targetProgram;
            wetFadePhase = 1;
            wetFadePos = 0;
            wetFadeLength = juce::jmax (1, (int) (0.05 * currentSampleRate));
        }
        else if (wetFadePhase == 1 && targetProgram == dspProgram)
        {
            wetFadePhase = 2;
            wetFadePos = wetFadeLength - wetFadePos; // symmetric return
        }
        else if (wetFadePhase != 0)
        {
            pendingProgram = targetProgram;
        }
    }

    // Pre-Delay target (v1.1 fix): start / retarget the dual-tap
    // crossfade when the target moves by more than ~1.5 ms. The tap
    // positions themselves never glide.
    {
        const float targetMs = preDelayParameter->load();
        if (! preDelayFading && std::abs (targetMs - preDelayActiveMs) > 1.5f)
        {
            preDelayFadeFromMs = preDelayActiveMs;
            preDelayFadeToMs = targetMs;
            preDelayFadePos = 0;
            preDelayFadeLength = juce::jmax (1, (int) (0.09 * currentSampleRate));
            preDelayFading = true;
        }
        else if (preDelayFading && std::abs (targetMs - preDelayFadeToMs) > 0.01f)
        {
            const float alpha = (float) preDelayFadePos / (float) preDelayFadeLength;
            preDelayFadeFromMs = preDelayFadeFromMs + (preDelayFadeToMs - preDelayFadeFromMs) * alpha;
            preDelayFadeToMs = targetMs;
            preDelayFadePos = 0;
        }
    }

    smoothedMix.setTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);

    const float* inL = buffer.getReadPointer (0);
    const float* inR = numIn > 1 ? buffer.getReadPointer (1) : inL;
    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);

    const float preDelayFromSamples = (float) (preDelayFadeFromMs / 1000.0 * currentSampleRate);
    const float preDelayToSamples = (float) (preDelayFadeToMs / 1000.0 * currentSampleRate);
    const float preDelayActiveSamples = (float) (preDelayActiveMs / 1000.0 * currentSampleRate);

    for (int n = 0; n < numSamples; ++n)
    {
        const float mix = smoothedMix.getNextValue();
        const float outGain = smoothedOutputGain.getNextValue();
        const float wetAmt = smoothedBypassGain.getNextValue();

        const float dryL = inL[n], dryR = inR[n];

        // The reverb always runs, even while bypassed, so its state
        // stays live and un-bypassing never clicks or cold-starts.
        // Full bandwidth: no input/output band-limit filters at all.
        const float tankIn = (dryL + dryR) * 0.5f;
        preDelayLine.pushSample (0, tankIn);
        float delayed = 0.0f;
        if (preDelayFading)
        {
            const float alpha = (float) preDelayFadePos / (float) preDelayFadeLength;
            const float oldTap = preDelayLine.popSample (0, preDelayFromSamples, false);
            const float newTap = preDelayLine.popSample (0, preDelayToSamples, true);
            delayed = oldTap * (1.0f - alpha) + newTap * alpha;
            if (++preDelayFadePos >= preDelayFadeLength)
            {
                preDelayFading = false;
                preDelayActiveMs = preDelayFadeToMs;
            }
        }
        else
        {
            delayed = preDelayLine.popSample (0, preDelayActiveSamples, true);
        }

        // Wet fade for program changes: advance the dip / return and
        // switch the tank tuning at the bottom of the dip.
        if (wetFadePhase == 1)
        {
            wetFadeGain = 1.0f - (float) (++wetFadePos) / (float) wetFadeLength;
            if (wetFadePos >= wetFadeLength)
            {
                wetFadeGain = 0.0f;
                dspProgram = pendingProgram;
                reverb.updateParameters (dspProgram,
                                         smoothedDecay.getCurrentValue(),
                                         smoothedDamping.getCurrentValue(),
                                         smoothedBassDecay.getCurrentValue(),
                                         smoothedDiffusion.getCurrentValue(),
                                         smoothedShape.getCurrentValue(),
                                         smoothedSpread.getCurrentValue());
                wetFadePhase = 2;
                wetFadePos = 0;
            }
        }
        else if (wetFadePhase == 2)
        {
            wetFadeGain = (float) (++wetFadePos) / (float) wetFadeLength;
            if (wetFadePos >= wetFadeLength)
            {
                wetFadeGain = 1.0f;
                wetFadePhase = 0;
            }
        }

        float wetL = 0.0f, wetR = 0.0f;
        reverb.process (delayed, wetL, wetR);
        wetL *= wetFadeGain;
        wetR *= wetFadeGain;

        const float processedL = (dryL * (1.0f - mix) + wetL * mix) * outGain;
        const float processedR = (dryR * (1.0f - mix) + wetR * mix) * outGain;

        outL[n] = dryL * (1.0f - wetAmt) + processedL * wetAmt;
        outR[n] = dryR * (1.0f - wetAmt) + processedR * wetAmt;
    }
}

juce::AudioProcessorEditor* RetroVerb480AudioProcessor::createEditor()
{ return new RetroVerb480AudioProcessorEditor (*this); }

void RetroVerb480AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
    {
        // A/B slots ride along as a child tree of the APVTS state so
        // they survive DAW save / reopen. v1.0.0 hosts / states simply
        // never wrote this child (see setStateInformation).
        juce::ValueTree abState ("ABState");
        abState.setProperty ("activeSlot", activeABSlot, nullptr);
        abState.setProperty ("slotA", rv480::snapshotToJSONString (abSlotA), nullptr);
        abState.setProperty ("slotB", rv480::snapshotToJSONString (abSlotB), nullptr);
        state.addChild (abState, -1, nullptr);

        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        copyXmlToBinary (*xml, destData);
    }
}
void RetroVerb480AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        // Read the A/B child (if any) before handing the tree to the
        // APVTS. Missing child = v1.0.0 state: slots stay empty.
        auto abChild = tree.getChildWithName ("ABState");
        abSlotA = {};
        abSlotB = {};
        activeABSlot = 0;
        if (abChild.isValid())
        {
            abSlotA = rv480::snapshotFromJSONString (abChild.getProperty ("slotA", "").toString());
            abSlotB = rv480::snapshotFromJSONString (abChild.getProperty ("slotB", "").toString());
            activeABSlot = juce::jlimit (0, 1, (int) abChild.getProperty ("activeSlot", 0));
        }
        apvts.replaceState (tree);
        lastPreset = -1;
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RetroVerb480AudioProcessor(); }
