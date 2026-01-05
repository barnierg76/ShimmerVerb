cmake_minimum_required(VERSION 3.22)

project(ShimmerVerb VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Build architectures")

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(JUCE)

set(PLUGIN_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

set(DSP_SOURCES
    Source/DSP/PitchShifter.cpp
    Source/DSP/PitchShifter.h
    Source/DSP/DiffusionNetwork.cpp
    Source/DSP/DiffusionNetwork.h
    Source/DSP/ShimmerEngine.cpp
    Source/DSP/ShimmerEngine.h
)

set(UI_SOURCES
    Source/UI/UIHelpers.h
    Source/UI/OrganicLookAndFeel.cpp
    Source/UI/OrganicLookAndFeel.h
    Source/UI/OrganicKnob.cpp
    Source/UI/OrganicKnob.h
    Source/UI/GlowButton.cpp
    Source/UI/GlowButton.h
    Source/UI/AudioVisualizer.cpp
    Source/UI/AudioVisualizer.h
)

juce_add_plugin(ShimmerVerb
    VERSION 1.0.0
    COMPANY_NAME "ShimmerAudio"
    BUNDLE_ID "com.shimmeraudio.shimmerverb"
    PLUGIN_MANUFACTURER_CODE Shim
    PLUGIN_CODE Smvb
    FORMATS AU VST3
    PRODUCT_NAME "ShimmerVerb"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_CATEGORIES "Fx" "Reverb"
    AU_MAIN_TYPE "kAudioUnitType_Effect"
    AU_EXPORT_PREFIX "ShimmerVerbAU"
    AU_SANDBOX_SAFE TRUE
)

juce_generate_juce_header(ShimmerVerb)

target_sources(ShimmerVerb PRIVATE ${PLUGIN_SOURCES} ${DSP_SOURCES} ${UI_SOURCES})

target_include_directories(ShimmerVerb
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/Source/DSP
        ${CMAKE_CURRENT_SOURCE_DIR}/Source/UI
        ${CMAKE_CURRENT_SOURCE_DIR}/Source/Utils
)

target_compile_definitions(ShimmerVerb
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(ShimmerVerb
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
        juce::juce_opengl
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
