cmake_minimum_required(VERSION 3.22)

# Minimum macOS version: 10.13 (High Sierra) on Intel.
# The arm64 (Apple Silicon) slice automatically gets 11.0 as its minimum.
# This must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(RetroVerb480 VERSION 1.3.0)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.10
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(RetroVerb480
    COMPANY_NAME            "keiso"
    COMPANY_COPYRIGHT       "Copyright (c) 2026 keiso"
    BUNDLE_ID               "com.keiso.retroverb480"
    PLUGIN_MANUFACTURER_CODE Keis
    PLUGIN_CODE             RV48
    FORMATS                 VST3 AU Standalone
    PRODUCT_NAME            "ReviVerb 480"
    DESCRIPTION             "Clean full-bandwidth digital reverb in the style of a classic high-end hardware digital reverb (Shape / Spread build-up, Hall / Room / Plate / Ambience programs)"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES         Fx Reverb
    AU_MAIN_TYPE            kAudioUnitType_Effect
)

juce_generate_juce_header(RetroVerb480)

target_sources(RetroVerb480 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/ParameterSnapshot.h)

target_compile_definitions(RetroVerb480 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(RetroVerb480
    PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Optional headless DSP test harness (not part of the shipped plugin build;
# the GitHub workflow does not enable it).
option(RETRO_VERB_480_BUILD_TESTS "Build the ReviVerb 480 DSP test harness" OFF)
if(RETRO_VERB_480_BUILD_TESTS)
    juce_add_console_app(RetroVerb480Test PRODUCT_NAME "RetroVerb480Test" VERSION 1.3.0)
    juce_generate_juce_header(RetroVerb480Test)
    target_sources(RetroVerb480Test PRIVATE
        Test/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/ParameterSnapshot.h)
    target_compile_definitions(RetroVerb480Test PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Name="ReviVerb 480"
        JucePlugin_Desc="Digital reverb"
        JucePlugin_Manufacturer="keiso"
        JucePlugin_ManufacturerCode=0x4b656973
        JucePlugin_PluginCode=0x52563438
        JucePlugin_VersionString="1.3.0")
    target_link_libraries(RetroVerb480Test
        PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

# Optional UI capture tool (renders the editor to ui-capture.png;
# not part of the shipped plugin build).
option(RETRO_VERB_480_BUILD_CAPTURE "Build the ReviVerb 480 UI capture tool" OFF)
if(RETRO_VERB_480_BUILD_CAPTURE)
    juce_add_console_app(RetroVerb480Capture PRODUCT_NAME "RetroVerb480Capture" VERSION 1.3.0)
    juce_generate_juce_header(RetroVerb480Capture)
    target_sources(RetroVerb480Capture PRIVATE
        Tools/CaptureMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/ParameterSnapshot.h)
    target_compile_definitions(RetroVerb480Capture PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="ReviVerb 480"
        JucePlugin_Desc="Digital reverb"
        JucePlugin_Manufacturer="keiso"
        JucePlugin_ManufacturerCode=0x4b656973
        JucePlugin_PluginCode=0x52563438
        JucePlugin_VersionString="1.3.0")
    target_link_libraries(RetroVerb480Capture
        PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
