#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class RetroVerb480AudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RetroVerb480AudioProcessorEditor (RetroVerb480AudioProcessor& processor);
    ~RetroVerb480AudioProcessorEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    void timerCallback() override;
    void setupRotarySlider (juce::Slider& slider, juce::Label& label,
                            const juce::String& name, int textBoxWidth, int textBoxHeight);
    // Preset menu (v1.1): factory presets + user presets + actions in
    // one ComboBox, managed manually (no attachment - the factory
    // preset parameter is driven from the selection handler).
    void rebuildPresetMenu();
    void refreshPresetSelectionDisplay();
    void handlePresetSelection();
    void saveUserPresetFlow();
    void deleteUserPresetFlow();
    void updateABButtons();
    RetroVerb480AudioProcessor& audioProcessor;
    juce::Label titleLabel, programLabel, presetLabel, versionLabel;
    juce::ComboBox programBox, presetBox;
    juce::ToggleButton powerToggle { "ON" };
    juce::TextButton abButtonA { "A" }, abCopyButton, abButtonB { "B" };
    juce::StringArray userPresetNames;
    juce::String currentUserPresetName; // empty = factory selection shown
    struct SliderWithLabel { juce::Slider slider; juce::Label label; };
    SliderWithLabel decaySlider, shapeSlider, spreadSlider, preDelaySlider,
                    bassDecaySlider, dampingSlider, diffusionSlider,
                    mixSlider, outputSlider;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment, shapeAttachment, spreadAttachment,
                                      preDelayAttachment, bassDecayAttachment,
                                      dampingAttachment, diffusionAttachment,
                                      mixAttachment, outputAttachment;
    std::unique_ptr<ComboBoxAttachment> programAttachment; // presetBox is manual (see above)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerb480AudioProcessorEditor)
};
