cmake_minimum_required(VERSION 3.22)
project(AirSuppressor VERSION 0.2.0)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# Target e nome do plugin agora são AirSuppressor.
juce_add_plugin(AirSuppressor
    COMPANY_NAME "OpenSource"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Opsc
    PLUGIN_CODE Asup
    FORMATS VST3
    PRODUCT_NAME "Air Suppressor")

target_sources(AirSuppressor PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp)

target_compile_definitions(AirSuppressor PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(AirSuppressor PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_gui_basics
    juce::juce_gui_extra)

target_compile_features(AirSuppressor PRIVATE cxx_std_17)
