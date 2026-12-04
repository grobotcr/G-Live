cmake_minimum_required(VERSION 3.22)
project(RefugioSuite VERSION 0.5.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(REFUGIO_DSP_ONLY "Build offline DSP tests without JUCE" OFF)
enable_testing()
add_executable(refugio_dsp_tests tests/DSPTests.cpp)
target_include_directories(refugio_dsp_tests PRIVATE Source)
add_test(NAME refugio_dsp_tests COMMAND refugio_dsp_tests)
if(REFUGIO_DSP_ONLY)
    return()
endif()
if(REFUGIO_JUCE_PATH)
    add_subdirectory("${REFUGIO_JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()
juce_add_plugin(RefugioSuite
    COMPANY_NAME "Refugio Audio"
    BUNDLE_ID "com.refugioaudio.glive"
    PLUGIN_MANUFACTURER_CODE Rfga
    PLUGIN_CODE Rsu3
    FORMATS VST3
    PRODUCT_NAME "G-LIVE"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx)
target_sources(RefugioSuite PRIVATE Source/PluginProcessor.cpp Source/PluginProcessor.h Source/PluginEditor.cpp Source/PluginEditor.h Source/DSP.h)
target_compile_definitions(RefugioSuite PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(RefugioSuite PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
juce_add_binary_data(GLiveAssets NAMESPACE GLiveAssets SOURCES Assets/g-live-logo.svg)
target_link_libraries(RefugioSuite PRIVATE GLiveAssets)
add_executable(gasuite_preset_tests tests/PresetIntegrationTests.cpp)
target_include_directories(gasuite_preset_tests PRIVATE Source $<TARGET_PROPERTY:juce::juce_audio_utils,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_definitions(gasuite_preset_tests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
target_link_libraries(gasuite_preset_tests PRIVATE RefugioSuite)
add_test(NAME gasuite_preset_tests COMMAND gasuite_preset_tests)
