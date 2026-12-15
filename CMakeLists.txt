cmake_minimum_required(VERSION 3.22)

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architectures")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

project(GangsClipper VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(CTest)
option(GANGS_BUILD_PLUGIN "Build the JUCE plug-in formats" ON)

if(BUILD_TESTING)
    add_executable(GangsClipperCurveChecks Tests/CurveChecks.cpp)
    target_include_directories(GangsClipperCurveChecks PRIVATE Source)
    add_test(NAME GangsClipper.Curve COMMAND GangsClipperCurveChecks)
endif()

if(NOT GANGS_BUILD_PLUGIN)
    return()
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.18-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(GangsClipperArtwork
    HEADER_NAME GangsClipperArtwork.h
    NAMESPACE GangsClipperArtwork
    SOURCES
        Assets/PanelShell.png
        Assets/ChromeKnob.png
        Assets/BrandLogo.png
        Assets/TitleModerniz.png
        Assets/ThresholdLabel.png
        Assets/PostGainLabel.png
        Assets/UnitsLabel.png
        Assets/OversamplingLabel.png)

set(plugin_formats VST3)
if(APPLE)
    list(APPEND plugin_formats AU)
endif()

juce_add_plugin(GangsClipper
    COMPANY_NAME "GANGS AUDIO"
    BUNDLE_ID "com.gangsaudio.gangsclipper"
    PLUGIN_MANUFACTURER_CODE Gngs
    PLUGIN_CODE Gclp
    PRODUCT_NAME "GANGS CLIPPER"
    DESCRIPTION "GANGS CLIPPER"
    FORMATS ${plugin_formats}
    VST3_CATEGORIES Fx Distortion
    AU_MAIN_TYPE kAudioUnitType_Effect
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(GangsClipper PRIVATE
    Source/SoftClipCurve.h
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp)

target_compile_definitions(GangsClipper PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(GangsClipper
    PRIVATE
        GangsClipperArtwork
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags)

file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/package-version.txt" CONTENT "${PROJECT_VERSION}\n")
