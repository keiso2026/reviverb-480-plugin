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
        juce::StringArray { "Init", "Vocal Hall", "Studio Room", "Bright Plate", "Ambience" }, 0));
    return layout;
}

void RetroVerb480AudioProcessor::setParameterValue (const char* parameterID, float plainValue)
{
    if (auto* param = apvts.getParameter (parameterID))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

void RetroVerb480AudioProcessor::applyPresetIfChanged()
{
    const int preset = (int) presetParameter->load();
    if (lastPreset < 0) { lastPreset = preset; return; }
    if (preset == lastPreset) return;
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

    smoothedPreDelayMs.reset (sampleRate, 0.03);
    smoothedDecay.reset (sampleRate, 0.05);
    smoothedDamping.reset (sampleRate, 0.05);
    smoothedBassDecay.reset (sampleRate, 0.05);
    smoothedDiffusion.reset (sampleRate, 0.05);
    smoothedShape.reset (sampleRate, 0.05);
    smoothedSpread.reset (sampleRate, 0.05);
    smoothedMix.reset (sampleRate, 0.02);
    smoothedOutputGain.reset (sampleRate, 0.02);
    smoothedBypassGain.reset (sampleRate, 0.04);
    smoothedPreDelayMs.setCurrentAndTargetValue (preDelayParameter->load());
    smoothedDecay.setCurrentAndTargetValue (decayParameter->load());
    smoothedDamping.setCurrentAndTargetValue (dampingParameter->load());
    smoothedBassDecay.setCurrentAndTargetValue (bassDecayParameter->load());
    smoothedDiffusion.setCurrentAndTargetValue (diffusionParameter->load());
    smoothedShape.setCurrentAndTargetValue (shapeParameter->load());
    smoothedSpread.setCurrentAndTargetValue (spreadParameter->load());
    smoothedMix.setCurrentAndTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setCurrentAndTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);
    reverb.updateParameters ((int) programParameter->load(), decayParameter->load(),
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
    reverb.updateParameters ((int) programParameter->load(),
                             smoothedDecay.getCurrentValue(),
                             smoothedDamping.getCurrentValue(),
                             smoothedBassDecay.getCurrentValue(),
                             smoothedDiffusion.getCurrentValue(),
                             smoothedShape.getCurrentValue(),
                             smoothedSpread.getCurrentValue());

    smoothedPreDelayMs.setTargetValue (preDelayParameter->load());
    smoothedMix.setTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);

    const float* inL = buffer.getReadPointer (0);
    const float* inR = numIn > 1 ? buffer.getReadPointer (1) : inL;
    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);

    for (int n = 0; n < numSamples; ++n)
    {
        const float preDelaySamples = (float) (smoothedPreDelayMs.getNextValue() / 1000.0 * currentSampleRate);
        const float mix = smoothedMix.getNextValue();
        const float outGain = smoothedOutputGain.getNextValue();
        const float wetAmt = smoothedBypassGain.getNextValue();

        const float dryL = inL[n], dryR = inR[n];

        // The reverb always runs, even while bypassed, so its state
        // stays live and un-bypassing never clicks or cold-starts.
        // Full bandwidth: no input/output band-limit filters at all.
        const float tankIn = (dryL + dryR) * 0.5f;
        preDelayLine.pushSample (0, tankIn);
        preDelayLine.setDelay (preDelaySamples);
        const float delayed = preDelayLine.popSample (0);

        float wetL = 0.0f, wetR = 0.0f;
        reverb.process (delayed, wetL, wetR);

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
        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        copyXmlToBinary (*xml, destData);
    }
}
void RetroVerb480AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
        lastPreset = -1;
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RetroVerb480AudioProcessor(); }
