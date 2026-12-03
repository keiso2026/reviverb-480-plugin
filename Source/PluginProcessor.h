#pragma once
#include <JuceHeader.h>
#include "Verb480Reverb.h"

// Retro Verb 480 - clean, full-bandwidth digital reverb in the style
// of a classic high-end hardware digital reverb (sonic model only;
// the product name / GUI use neither the hardware maker's name nor
// the vendor name).
// Parameters (APVTS):
//  bypass    bool, false=ON. ~40 ms crossfade, DSP always runs.
//  program   choice Hall/Room/Plate/Ambience, default Hall.
//            Program switches the tank tuning only.
//  decay     0.3..20.0 s (log), default 2.8.
//  shape     0..100 %, default 50. Build-up contour.
//  spread    0..100 %, default 50. Build-up speed.
//  preDelay  0..250 ms, default 20.
//  bassDecay 0.25..2.0 x, default 1.0. Low-band decay multiplier.
//  damping   1000..20000 Hz (log), default 8000. HF decay.
//  diffusion 0..100 %, default 80.
//  mix       0..100 %, default 100 (the user uses sends, not inserts).
//  output    -24..+12 dB, default 0.
//  preset    choice Init/Vocal Hall/Studio Room/Bright Plate/Ambience.
//            Changing it sets program + listed parameters
//            (lastPreset pattern, never applied on state load).
// No Chorus parameter: modulation is internal, random and fixed-depth.
class RetroVerb480AudioProcessor final : public juce::AudioProcessor
{
public:
    RetroVerb480AudioProcessor();
    ~RetroVerb480AudioProcessor() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }
    Verb480Reverb& getReverb() { return reverb; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static constexpr const char* bypassParameterID    = "bypass";
    static constexpr const char* programParameterID   = "program";
    static constexpr const char* decayParameterID     = "decay";
    static constexpr const char* shapeParameterID     = "shape";
    static constexpr const char* spreadParameterID    = "spread";
    static constexpr const char* preDelayParameterID  = "preDelay";
    static constexpr const char* bassDecayParameterID = "bassDecay";
    static constexpr const char* dampingParameterID   = "damping";
    static constexpr const char* diffusionParameterID = "diffusion";
    static constexpr const char* mixParameterID       = "mix";
    static constexpr const char* outputParameterID    = "output";
    static constexpr const char* presetParameterID    = "preset";
private:
    void applyPresetIfChanged();
    void setParameterValue (const char* parameterID, float plainValue);
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float>* bypassParameter = nullptr;
    std::atomic<float>* programParameter = nullptr;
    std::atomic<float>* decayParameter = nullptr;
    std::atomic<float>* shapeParameter = nullptr;
    std::atomic<float>* spreadParameter = nullptr;
    std::atomic<float>* preDelayParameter = nullptr;
    std::atomic<float>* bassDecayParameter = nullptr;
    std::atomic<float>* dampingParameter = nullptr;
    std::atomic<float>* diffusionParameter = nullptr;
    std::atomic<float>* mixParameter = nullptr;
    std::atomic<float>* outputParameter = nullptr;
    std::atomic<float>* presetParameter = nullptr;
    int lastPreset = -1;

    Verb480Reverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> preDelayLine;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedPreDelayMs;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedDecay, smoothedDamping, smoothedBassDecay;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDiffusion, smoothedShape, smoothedSpread, smoothedMix, smoothedOutputGain, smoothedBypassGain;
    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerb480AudioProcessor)
};
