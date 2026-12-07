#include "PluginProcessor.h"
#include "PluginEditor.h"

// Layout (window 680x380, padding 16 -> inner 648x348, y 16..364):
//   title            y 16..46   (30)
//   gap 6
//   selector row     y 52..80   (28): Program label 64 + 6 + combo
//                        170, gap 12, Preset label 56 + 6 + combo 144,
//                        gap 8, A button 26 + 4 + copy button 22 + 4 +
//                        B button 26, gap 8, ON toggle 76 on the right
//                        = 632 <= 648 (slack 16)
//   gap 10
//   row A            y 90..240  (150): Decay column 200 wide on the
//                        left (LED-style numeric seconds display),
//                        gap 12, then Shape / Spread / Pre-Delay,
//                        3 x 145 wide (each: label 20 + slider 130)
//   gap 6
//   row B            y 246..344 (98): Bass Decay / Damping /
//                        Diffusion / Mix / Output, 5 x 129 = 645
//                        <= 648 (each: label 18 + slider 80;
//                        text boxes 84 wide fit the 129-wide columns)
//   version label    y 364..378, right-aligned, in the bottom strip
//                        below the content area (ends 344), so it can
//                        never overlap a knob.
RetroVerb480AudioProcessorEditor::RetroVerb480AudioProcessorEditor (RetroVerb480AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();

    titleLabel.setText ("ReviVerb 480", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::whitesmoke);
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);

    programLabel.setText ("Program", juce::dontSendNotification);
    programLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    programLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (programLabel);
    for (const auto& name : { "Hall", "Room", "Plate", "Ambience" })
        programBox.addItem (name, programBox.getNumItems() + 1);
    addAndMakeVisible (programBox);
    programAttachment = std::make_unique<ComboBoxAttachment> (apvts, RetroVerb480AudioProcessor::programParameterID, programBox);

    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);
    addAndMakeVisible (presetBox);
    rebuildPresetMenu();
    presetBox.onChange = [this] { handlePresetSelection(); };

    // A/B comparison buttons: the active slot is lit. Switching
    // auto-keeps the edits of the slot being left (processor side).
    for (auto* button : { &abButtonA, &abButtonB })
    {
        button->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
        button->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4da3ff));
        button->setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
        button->setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        addAndMakeVisible (*button);
    }
    abButtonA.onClick = [this] { audioProcessor.setActiveABSlot (0); updateABButtons(); };
    abButtonB.onClick = [this] { audioProcessor.setActiveABSlot (1); updateABButtons(); };

    // Copy A -> B sits between the slot buttons. It only copies the
    // stored snapshot; it does not switch slots or change the sound.
    abCopyButton.setButtonText (juce::String::fromUTF8 ("→"));
    abCopyButton.setTitle ("Copy A to B");
    abCopyButton.setTooltip ("Copy A to B");
    abCopyButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
    abCopyButton.setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
    abCopyButton.onClick = [this] { audioProcessor.copyABSlotAToB(); updateABButtons(); };
    addAndMakeVisible (abCopyButton);
    updateABButtons();

    powerToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    powerToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff4da3ff));
    const bool effectOn = apvts.getRawParameterValue (RetroVerb480AudioProcessor::bypassParameterID)->load() < 0.5f;
    powerToggle.setToggleState (effectOn, juce::dontSendNotification);
    powerToggle.onClick = [this]
    {
        const bool on = powerToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (RetroVerb480AudioProcessor::bypassParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (on ? 0.0f : 1.0f));
            param->endChangeGesture();
        }
    };
    addAndMakeVisible (powerToggle);

    setupRotarySlider (decaySlider.slider, decaySlider.label, "Decay", 90, 20);
    decaySlider.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0a140a));
    decaySlider.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xff7dff8a));
    decaySlider.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff2a3a2a));
    setupRotarySlider (shapeSlider.slider, shapeSlider.label, "Shape", 84, 20);
    setupRotarySlider (spreadSlider.slider, spreadSlider.label, "Spread", 84, 20);
    setupRotarySlider (preDelaySlider.slider, preDelaySlider.label, "Pre-Delay", 84, 20);
    setupRotarySlider (bassDecaySlider.slider, bassDecaySlider.label, "Bass Decay", 84, 16);
    setupRotarySlider (dampingSlider.slider, dampingSlider.label, "Damping", 84, 16);
    setupRotarySlider (diffusionSlider.slider, diffusionSlider.label, "Diffusion", 84, 16);
    setupRotarySlider (mixSlider.slider, mixSlider.label, "Mix", 84, 16);
    setupRotarySlider (outputSlider.slider, outputSlider.label, "Output", 84, 16);

    decayAttachment     = std::make_unique<SliderAttachment> (apvts, RetroVerb480AudioProcessor::decayParameterID, decaySlider.slider);
    shapeAttachment     = std::make_unique<SliderAttachment> (apvts, RetroVerb480AudioProcessor::shapeParameterID, shapeSlider.slider);
    spreadAttachment    = std::make_unique<SliderAttachment> (apvts, RetroVerb480AudioProcessor::spreadParameterID, spreadSlider.slider);
    preDelayAttachment  = std::make_unique<SliderAttachment> (apvts, RetroVerb480AudioProcessor::preDelayParameterID, preDelaySlider.slider);
    bassDecayAttachment = std::make_unique<SliderAttachment> (apvts, RetroVerb480AudioProcessor::bassDecayParameterID, bassDecaySlider.slider);
    dampingAttachment   = std::make_unique<SliderAttachment> (apvts, RetroVerb480AudioProcessor::dampingParameterID, dampingSlider.slider);
    diffusionAttachment = std::make_unique<SliderAttachment> (apvts, RetroVerb480AudioProcessor::diffusionParameterID, diffusionSlider.slider);
    mixAttachment       = std::make_unique<SliderAttachment> (apvts, RetroVerb480AudioProcessor::mixParameterID, mixSlider.slider);
    outputAttachment    = std::make_unique<SliderAttachment> (apvts, RetroVerb480AudioProcessor::outputParameterID, outputSlider.slider);

    // Version from the project definition (CMake project VERSION via
    // ProjectInfo), never hard-coded separately.
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (versionLabel);

    setSize (680, 380);
    startTimerHz (10);
}
RetroVerb480AudioProcessorEditor::~RetroVerb480AudioProcessorEditor() { stopTimer(); }

void RetroVerb480AudioProcessorEditor::setupRotarySlider (juce::Slider& slider, juce::Label& label,
                                                         const juce::String& name, int textBoxWidth, int textBoxHeight)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, textBoxWidth, textBoxHeight);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4da3ff));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
    slider.setColour (juce::Slider::thumbColourId, juce::Colours::whitesmoke);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::lightgrey);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

void RetroVerb480AudioProcessorEditor::timerCallback()
{
    const bool effectOn = audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerb480AudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerToggle.getToggleState() != effectOn)
        powerToggle.setToggleState (effectOn, juce::dontSendNotification);

    // Keep the A/B highlight and the factory preset display in sync
    // with changes that did not come from this editor (automation,
    // state load). While a user preset is shown it owns the display.
    updateABButtons();
    if (currentUserPresetName.isEmpty())
        refreshPresetSelectionDisplay();
}

//==============================================================================
// Preset menu: factory presets (IDs 1..15, driven through the preset
// parameter exactly as before), user presets (IDs 1000+index, applied
// from their JSON files), and the save / delete actions (IDs 9001 /
// 9002). Item IDs are rebuilt together with the menu, so the handler
// always resolves user items against the current name list.

namespace
{
constexpr int userPresetIdBase = 1000;
constexpr int saveActionId = 9001;
constexpr int deleteActionId = 9002;
const juce::StringArray factoryPresetNames {
    "Init", "Vocal Hall", "Studio Room", "Bright Plate", "Ambience",
    "Vocal Plate", "Snare Plate", "Fat Plate", "Large Church", "Jazz Hall",
    "Music Club", "Wood Room", "Small & Bright", "Large Ambience", "Parking Hall"
};
} // namespace

void RetroVerb480AudioProcessorEditor::rebuildPresetMenu()
{
    userPresetNames = audioProcessor.getUserPresetNames();
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < factoryPresetNames.size(); ++i)
        presetBox.addItem (factoryPresetNames[i], i + 1);
    if (! userPresetNames.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("User Presets");
        for (int i = 0; i < userPresetNames.size(); ++i)
            presetBox.addItem ("User: " + userPresetNames[i], userPresetIdBase + i);
    }
    presetBox.addSeparator();
    presetBox.addItem ("Save Current as User Preset...", saveActionId);
    presetBox.addItem ("Delete User Preset...", deleteActionId);
    refreshPresetSelectionDisplay();
}

void RetroVerb480AudioProcessorEditor::refreshPresetSelectionDisplay()
{
    int wantedId = 0;
    if (currentUserPresetName.isNotEmpty())
    {
        const int idx = userPresetNames.indexOf (currentUserPresetName);
        if (idx >= 0)
            wantedId = userPresetIdBase + idx;
        else
            currentUserPresetName.clear(); // file vanished; fall back
    }
    if (wantedId == 0)
    {
        const int factoryIndex = (int) audioProcessor.getValueTreeState()
            .getRawParameterValue (RetroVerb480AudioProcessor::presetParameterID)->load();
        wantedId = juce::jlimit (0, factoryPresetNames.size() - 1, factoryIndex) + 1;
    }
    if (presetBox.getSelectedId() != wantedId)
        presetBox.setSelectedId (wantedId, juce::dontSendNotification);
}

void RetroVerb480AudioProcessorEditor::handlePresetSelection()
{
    const int id = presetBox.getSelectedId();

    if (id >= 1 && id <= factoryPresetNames.size())
    {
        currentUserPresetName.clear();
        if (auto* param = audioProcessor.getValueTreeState()
                .getParameter (RetroVerb480AudioProcessor::presetParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 ((float) (id - 1)));
            param->endChangeGesture();
        }
        return;
    }

    if (id >= userPresetIdBase && id < userPresetIdBase + userPresetNames.size())
    {
        const auto name = userPresetNames[id - userPresetIdBase];
        if (audioProcessor.loadUserPreset (name))
            currentUserPresetName = name;
        refreshPresetSelectionDisplay();
        return;
    }

    if (id == saveActionId)
    {
        saveUserPresetFlow();
        return;
    }

    if (id == deleteActionId)
    {
        deleteUserPresetFlow();
        return;
    }
}

void RetroVerb480AudioProcessorEditor::saveUserPresetFlow()
{
    auto* window = new juce::AlertWindow ("Save User Preset",
                                          "Enter a name for the current settings:",
                                          juce::AlertWindow::NoIcon);
    window->addTextEditor ("name", currentUserPresetName);
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create (
        [this, window] (int result)
        {
            if (result != 1)
            {
                refreshPresetSelectionDisplay();
                return;
            }
            const auto name = rv480::sanitiseUserPresetName (window->getTextEditorContents ("name"));
            if (name.isEmpty())
            {
                refreshPresetSelectionDisplay();
                return;
            }
            auto doSave = [this, name]
            {
                if (audioProcessor.saveUserPreset (name))
                    currentUserPresetName = name;
                rebuildPresetMenu();
            };
            if (audioProcessor.userPresetExists (name) && name != currentUserPresetName)
            {
                juce::AlertWindow::showOkCancelBox (
                    juce::AlertWindow::QuestionIcon, "Overwrite User Preset?",
                    "A user preset named \"" + name + "\" already exists. Overwrite it?",
                    "Overwrite", "Cancel", nullptr,
                    juce::ModalCallbackFunction::create (
                        [this, doSave] (int confirmed)
                        {
                            if (confirmed == 1)
                                doSave();
                            else
                                refreshPresetSelectionDisplay();
                        }));
            }
            else
            {
                doSave();
            }
        }), true);
}

void RetroVerb480AudioProcessorEditor::deleteUserPresetFlow()
{
    if (userPresetNames.isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync (
            juce::AlertWindow::InfoIcon, "Delete User Preset",
            "There are no user presets to delete.");
        refreshPresetSelectionDisplay();
        return;
    }

    auto* window = new juce::AlertWindow ("Delete User Preset",
                                          "Choose the user preset to delete:",
                                          juce::AlertWindow::NoIcon);
    window->addComboBox ("presetList", userPresetNames);
    if (currentUserPresetName.isNotEmpty())
        if (auto* box = window->getComboBoxComponent ("presetList"))
            box->setSelectedItemIndex (userPresetNames.indexOf (currentUserPresetName),
                                       juce::dontSendNotification);
    window->addButton ("Delete", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create (
        [this, window] (int result)
        {
            if (result != 1)
            {
                refreshPresetSelectionDisplay();
                return;
            }
            juce::String name;
            if (auto* box = window->getComboBoxComponent ("presetList"))
            {
                const int idx = box->getSelectedItemIndex();
                if (idx >= 0 && idx < userPresetNames.size())
                    name = userPresetNames[idx];
            }
            if (name.isEmpty())
            {
                refreshPresetSelectionDisplay();
                return;
            }
            juce::AlertWindow::showOkCancelBox (
                juce::AlertWindow::WarningIcon, "Delete User Preset?",
                "Delete the user preset \"" + name + "\"? This cannot be undone.",
                "Delete", "Cancel", nullptr,
                juce::ModalCallbackFunction::create (
                    [this, name] (int confirmed)
                    {
                        if (confirmed == 1)
                        {
                            audioProcessor.deleteUserPreset (name);
                            if (currentUserPresetName == name)
                                currentUserPresetName.clear();
                        }
                        rebuildPresetMenu();
                    }));
        }), true);
}

void RetroVerb480AudioProcessorEditor::updateABButtons()
{
    const bool aActive = audioProcessor.getActiveABSlot() == 0;
    if (abButtonA.getToggleState() != aActive)
        abButtonA.setToggleState (aActive, juce::dontSendNotification);
    if (abButtonB.getToggleState() == aActive)
        abButtonB.setToggleState (! aActive, juce::dontSendNotification);
}

void RetroVerb480AudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff202024)); }

void RetroVerb480AudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16); // 648 x 348, y 16..364

    titleLabel.setBounds (area.removeFromTop (30));
    area.removeFromTop (6);

    // Selector row: 64+6+170 + 12 + 56+6+144 + 8 + 26+4+22+4+26
    // + 8 + 76 = 632 <= 648 (slack 16).
    auto selectorRow = area.removeFromTop (28);
    powerToggle.setBounds (selectorRow.removeFromRight (76));
    selectorRow.removeFromRight (8);
    abButtonB.setBounds (selectorRow.removeFromRight (26));
    selectorRow.removeFromRight (4);
    abCopyButton.setBounds (selectorRow.removeFromRight (22));
    selectorRow.removeFromRight (4);
    abButtonA.setBounds (selectorRow.removeFromRight (26));
    selectorRow.removeFromRight (8);
    programLabel.setBounds (selectorRow.removeFromLeft (64));
    selectorRow.removeFromLeft (6);
    programBox.setBounds (selectorRow.removeFromLeft (170));
    selectorRow.removeFromLeft (12);
    presetLabel.setBounds (selectorRow.removeFromLeft (56));
    selectorRow.removeFromLeft (6);
    presetBox.setBounds (selectorRow.removeFromLeft (144));
    area.removeFromTop (10);

    // Row A (150 high): Decay 200 wide, then 3 knobs across the remaining 436.
    auto rowA = area.removeFromTop (150);
    {
        auto column = rowA.removeFromLeft (200);
        decaySlider.label.setBounds (column.removeFromTop (20));
        decaySlider.slider.setBounds (column.removeFromTop (130));
    }
    rowA.removeFromLeft (12);
    const int knobWidthA = rowA.getWidth() / 3; // 436 / 3 = 145
    for (auto* item : { &shapeSlider, &spreadSlider, &preDelaySlider })
    {
        auto column = rowA.removeFromLeft (knobWidthA);
        item->label.setBounds (column.removeFromTop (20));
        item->slider.setBounds (column.removeFromTop (130));
    }
    area.removeFromTop (6);

    // Row B (98 high): 5 knobs across the width (5 x 129 = 645 <= 648).
    auto rowB = area.removeFromTop (98);
    const int knobWidthB = rowB.getWidth() / 5; // 648 / 5 = 129
    for (auto* item : { &bassDecaySlider, &dampingSlider, &diffusionSlider, &mixSlider, &outputSlider })
    {
        auto column = rowB.removeFromLeft (knobWidthB);
        item->label.setBounds (column.removeFromTop (18));
        item->slider.setBounds (column.removeFromTop (80));
    }

    // Bottom-right strip below the content area (content ends at y 344).
    versionLabel.setBounds (getWidth() - 8 - 70, getHeight() - 16, 70, 14);
}
