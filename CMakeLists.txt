cmake_minimum_required(VERSION 3.22)
project(Psychedelic VERSION 3.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# --- JUCE -----------------------------------------------------------------
# Option A: point to a local JUCE checkout:  cmake -B build -DJUCE_PATH=/path/to/JUCE
# Option B: (default) JUCE is downloaded automatically.
if(JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(PLUGIN_FORMATS VST3 AU Standalone)
else()
    set(PLUGIN_FORMATS VST3 Standalone)
endif()

# On a build server (CI) do not try to copy the plug-in into the system folders
if(DEFINED ENV{CI})
    set(PSY_COPY_PLUGIN FALSE)
else()
    set(PSY_COPY_PLUGIN TRUE)
endif()

juce_add_plugin(Psychedelic
    COMPANY_NAME "Psychedelic Audio"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${PSY_COPY_PLUGIN}
    PLUGIN_MANUFACTURER_CODE Psyc
    PLUGIN_CODE Psyd
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "Psychedelic"
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

juce_generate_juce_header(Psychedelic)

target_sources(Psychedelic PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp)

target_include_directories(Psychedelic PRIVATE Source Source/DSP Source/UI)

target_compile_definitions(Psychedelic PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Psychedelic
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
