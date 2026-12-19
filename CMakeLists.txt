cmake_minimum_required(VERSION 3.22)
project(tunevocals VERSION 0.2.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT DEFINED JUCE_DIR)
    message(FATAL_ERROR "Set JUCE_DIR to the JUCE folder")
endif()
add_subdirectory("${JUCE_DIR}" JUCE)

juce_add_plugin(tunevocals
    COMPANY_NAME "Tunevocals Audio"
    BUNDLE_ID "audio.tunevocals.plugin"
    PLUGIN_MANUFACTURER_CODE Tnvc
    PLUGIN_CODE Tnvl
    FORMATS VST3
    PRODUCT_NAME "tunevocals"
    DESCRIPTION "Vocal pitch analysis and correction"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(tunevocals PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_definitions(tunevocals PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(tunevocals PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
