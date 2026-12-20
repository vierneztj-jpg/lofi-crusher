cmake_minimum_required(VERSION 3.22)

project(LoFiCrusher VERSION 1.0.0)

# Descarga JUCE automaticamente al configurar el proyecto
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.15
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(LoFiCrusher
    COMPANY_NAME "LoFi Studio"
    PLUGIN_MANUFACTURER_CODE Lfst
    PLUGIN_CODE Lfcr
    FORMATS VST3 Standalone
    PRODUCT_NAME "LoFi Crusher"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(LoFiCrusher
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h)

target_compile_definitions(LoFiCrusher
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(LoFiCrusher
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
