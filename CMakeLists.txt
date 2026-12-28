cmake_minimum_required(VERSION 3.22)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" MZ_VERSION LIMIT_COUNT 1)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(MidnightZero VERSION ${MZ_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(MidnightZero
    COMPANY_NAME "LexLongcoding" BUNDLE_ID com.lexlongcoding.midnightzero
    PLUGIN_MANUFACTURER_CODE LexL PLUGIN_CODE Mzro
    FORMATS VST3 Standalone PRODUCT_NAME "Midnight Zero"
    DESCRIPTION "Eight-operator FM synthesizer and drum machine"
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Instrument Synth Drum
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon.png")

set(MZ_SOURCES
    Source/PluginProcessor.cpp Source/ProcessorPatterns.cpp Source/Library.cpp Source/PluginEditor.cpp
    Source/UI/Theme.cpp Source/UI/Widgets.cpp Source/UI/Pages.cpp Source/UI/SeqView.cpp)
juce_add_binary_data(MidnightZeroFonts SOURCES
    Resources/Fonts/Michroma-Regular.ttf Resources/Fonts/BarlowSemiCondensed-Medium.ttf
    Resources/Fonts/BarlowSemiCondensed-SemiBold.ttf)
set_target_properties(MidnightZeroFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

function(mz_setup target)
    target_sources(${target} PRIVATE ${MZ_SOURCES})
    target_compile_definitions(${target} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0
        MZ_VERSION_STRING="${MZ_VERSION}")
    if(MSVC)
        target_compile_options(${target} PRIVATE /bigobj /utf-8 /fp:fast /EHsc)
    else()
        target_compile_options(${target} PRIVATE $<$<CONFIG:Release>:-O3 -ffast-math -fno-finite-math-only>)
    endif()
    target_link_libraries(${target} PRIVATE MidnightZeroFonts juce::juce_audio_utils juce::juce_audio_processors juce::juce_gui_basics
        PUBLIC juce::juce_recommended_config_flags)
    # No link-time optimization: GCC 11 crashes in it, the engine is a single unit anyway, and plainly linked
    # Windows programs are easier for virus scanners to recognize.
    if(MSVC)
        target_compile_options(${target} PRIVATE /guard:cf)
        target_link_options(${target} PRIVATE /guard:cf /CETCOMPAT)
    endif()
endfunction()
mz_setup(MidnightZero)

option(MZ_BUILD_TESTS "Build the test and screenshot tool" OFF)
if(MZ_BUILD_TESTS)
    juce_add_console_app(MidnightZeroTests PRODUCT_NAME "MidnightZeroTests")
    target_sources(MidnightZeroTests PRIVATE Tests/TestMain.cpp)
    mz_setup(MidnightZeroTests)
    target_compile_definitions(MidnightZeroTests PRIVATE JUCE_STANDALONE_APPLICATION=1 JucePlugin_Build_Standalone=0)

    # loads the finished VST3 like a DAW does, then closes it
    juce_add_console_app(MidnightZeroHostTest PRODUCT_NAME "MidnightZeroHostTest")
    target_sources(MidnightZeroHostTest PRIVATE Tests/HostTest.cpp)
    target_compile_features(MidnightZeroHostTest PRIVATE cxx_std_17)
    target_compile_definitions(MidnightZeroHostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(MidnightZeroHostTest PRIVATE juce::juce_audio_processors juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
endif()
