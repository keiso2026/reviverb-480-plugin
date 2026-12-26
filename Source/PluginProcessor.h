#pragma once
#include <JuceHeader.h>
#include "Verb480Reverb.h"
#include "ParameterSnapshot.h"

// ReviVerb 480 - clean, full-bandwidth digital reverb in the style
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
//  preset    choice Init/Vocal Hall/Studio Room/Bright Plate/Ambience/
//            Vocal Plate/Snare Plate/Fat Plate/Large Church/Jazz Hall/
//            Music Club/Wood Room/Small & Bright/Large Ambience/
//            Parking Hall (15 presets).
//            Changing it sets program + listed parameters
//            (lastPreset pattern, never applied on state load).
// No Chorus parameter: modulation is internal, random and fixed-depth.
// User presets (v1.1): named snapshots saved as JSON files, shown in
//            the editor's preset menu as "User: <name>" (see
//            ParameterSnapshot.h). A/B comparison (v1.1): two
//            snapshots auto-kept while editing, persisted in the DAW
//            state. Both exclude the preset selector itself.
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

    // --- Parameter snapshots (user presets + A/B; message thread) ---
    // Captures / applies the plain values of every parameter except
    // the factory preset selector.
    rv480::ParameterSnapshot captureParameterSnapshot();
    void applyParameterSnapshot (const rv480::ParameterSnapshot& snapshot);

    // --- A/B comparison ---
    // Switching slots auto-keeps the current edits in the outgoing
    // slot; an uninitialised incoming slot starts as a copy of the
    // current settings, an initialised one is applied.
    int getActiveABSlot() const { return activeABSlot; }
    void setActiveABSlot (int slot);
    void copyABSlotAToB();
    const rv480::ParameterSnapshot& getABSlot (int slot) const
    { return slot == 1 ? abSlotB : abSlotA; }

    // --- User presets (file IO; message thread only) ---
    juce::StringArray getUserPresetNames() const { return rv480::listUserPresetNames(); }
    bool userPresetExists (const juce::String& name) const { return rv480::userPresetExists (name); }
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name) { return rv480::deleteUserPreset (name); }

    // GUI preset-menu re-selection (v1.3.0): choosing the factory
    // preset that is ALREADY current changes no parameter value,
    // so the processBlock change poll (applyPresetIfChanged) would
    // never re-apply it. The editor calls this right after setting
    // the preset parameter from the menu; the next processBlock
    // then applies that preset once more. (Editor half: plain
    // button trigger + the editor's own PopupMenu; keep the two
    // halves together, do not revert to a ComboBox.)
    void requestPresetReapply (int index) { pendingPresetReapply.store (index); }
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
    // Editor-requested re-application of the current factory
    // preset; consumed by applyPresetIfChanged(). -1 = none.
    std::atomic<int> pendingPresetReapply { -1 };

    // A/B slots (message-thread owned; the audio thread never reads
    // them - switching applies values through the parameters).
    rv480::ParameterSnapshot abSlotA, abSlotB;
    int activeABSlot = 0;

    Verb480Reverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> preDelayLine;

    // Pre-Delay dual-tap crossfade (v1.1 fix): the delay time itself
    // is never smoothed (that pitch-bends the signal). When the target
    // changes by more than ~1.5 ms, the old tap and the new tap are
    // crossfaded over 90 ms with both taps held static.
    float preDelayActiveMs = 20.0f;   // current static tap (not fading)
    float preDelayFadeFromMs = 20.0f, preDelayFadeToMs = 20.0f;
    bool preDelayFading = false;
    int preDelayFadePos = 0, preDelayFadeLength = 1;

    // Program-change wet fade (v1.1 fix): when the Program parameter
    // changes, the wet signal dips to zero over 50 ms, the tank
    // tuning is switched at the bottom, then it fades back in over
    // 50 ms. dspProgram is the tuning actually loaded in the reverb.
    int dspProgram = 0, pendingProgram = 0;
    int wetFadePhase = 0; // 0 = idle, 1 = fading out, 2 = fading in
    int wetFadePos = 0, wetFadeLength = 1;
    float wetFadeGain = 1.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedDecay, smoothedDamping, smoothedBassDecay;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDiffusion, smoothedShape, smoothedSpread, smoothedMix, smoothedOutputGain, smoothedBypassGain;
    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerb480AudioProcessor)
};
