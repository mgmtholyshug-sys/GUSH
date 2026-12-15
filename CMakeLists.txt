cmake_minimum_required(VERSION 3.22)
project(GUSH VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(JUCE)

juce_add_plugin(GUSH
    COMPANY_NAME "ShugBeats"
    PLUGIN_MANUFACTURER_CODE Shug
    PLUGIN_CODE Gush
    FORMATS VST3 Standalone
    PRODUCT_NAME "GUSH"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Instrument" "Synth"
    BUNDLE_ID "com.shugbeats.gush"
    DESCRIPTION "GUSH — hyperpop wavetable weapon")

juce_generate_juce_header(GUSH)

target_sources(GUSH PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(GUSH PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    # This build box lacks the Xrandr/Xinerama/Xcursor dev headers (apt mirror
    # unreachable); JUCE falls back to core X11 display handling without them.
    # Harmless on Windows/macOS. Remove if building where the headers exist.
    JUCE_USE_XRANDR=0
    JUCE_USE_XINERAMA=0
    JUCE_USE_XCURSOR=0
    JUCE_USE_XINPUT=0)

target_link_libraries(GUSH PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

# JUCE 9's juce_graphics references libpng symbols without linking the system
# libpng itself on Linux; do it explicitly.
if (UNIX AND NOT APPLE)
    find_package(PNG REQUIRED)
    target_link_libraries(GUSH PRIVATE PNG::PNG)
endif()

# Headless smoke test: links the plugin shared code into a console app.
option(GUSH_BUILD_TESTS "Build the headless smoke test" ON)
if (GUSH_BUILD_TESTS)
    juce_add_console_app(GushHeadlessTest PRODUCT_NAME "GushHeadlessTest")
    juce_generate_juce_header(GushHeadlessTest)
    target_sources(GushHeadlessTest PRIVATE tests/HeadlessTest.cpp)
    target_compile_definitions(GushHeadlessTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0)
    target_link_libraries(GushHeadlessTest PRIVATE
        GUSH
        juce::juce_audio_utils
        juce::juce_dsp)
    if (UNIX AND NOT APPLE)
        target_link_libraries(GushHeadlessTest PRIVATE PNG::PNG)
    endif()
endif()
