cmake_minimum_required(VERSION 3.22)

project(AlphaCaribe VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
endif()

if(MSVC)
    # Static runtime: the plugin does not depend on an installed VC++ redistributable.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(ALPHA_BUILD_TESTS "Build the offline test harness" OFF)
set(ALPHA_JUCE_PATH "" CACHE PATH "Optional path to a local JUCE checkout")

if(ALPHA_JUCE_PATH)
    add_subdirectory(${ALPHA_JUCE_PATH} JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.15
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(ALPHA_FORMATS VST3)
if(APPLE)
    list(APPEND ALPHA_FORMATS AU)
endif()

juce_add_plugin(AlphaCaribe
    COMPANY_NAME                "Alpha"
    COMPANY_WEBSITE             "https://github.com/djfabiobachata/Alpha-Caribe"
    BUNDLE_ID                   com.alpha.alphacaribe
    PRODUCT_NAME                "Alpha Caribe"
    PLUGIN_MANUFACTURER_CODE    Alph
    PLUGIN_CODE                 AcRb
    FORMATS                     ${ALPHA_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
    DESCRIPTION                 "Channel strip for Salsa, Bachata and Merengue")

juce_add_binary_data(AlphaCaribeAssets
    HEADER_NAME AlphaAssets.h
    NAMESPACE   AlphaAssets
    SOURCES
        Resources/fonts/Anton-Regular.ttf
        Resources/fonts/AnonymousPro-Bold.ttf
        Resources/fonts/FiraSans-SemiBold.ttf)

set(ALPHA_SOURCES
    Source/PluginProcessor.cpp
    Source/InstrumentData.cpp
    Source/gui/AlphaLookAndFeel.cpp
    Source/gui/Widgets.cpp
    Source/gui/PluginEditor.cpp)

target_sources(AlphaCaribe PRIVATE ${ALPHA_SOURCES})
target_include_directories(AlphaCaribe PRIVATE Source)

set(ALPHA_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_XRANDR=0
    JUCE_USE_XINERAMA=0
    JUCE_USE_XSHM=0
    JUCE_USE_XRENDER=0
    JUCE_USE_XCURSOR=0
    ALPHA_VERSION_STRING="${PROJECT_VERSION}")

target_compile_definitions(AlphaCaribe PUBLIC ${ALPHA_DEFINITIONS})

target_link_libraries(AlphaCaribe
    PRIVATE
        AlphaCaribeAssets
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(ALPHA_BUILD_TESTS)
    juce_add_console_app(AlphaCaribeTests PRODUCT_NAME "AlphaCaribeTests")
    target_sources(AlphaCaribeTests PRIVATE tests/TestMain.cpp ${ALPHA_SOURCES})
    target_include_directories(AlphaCaribeTests PRIVATE Source)
    target_compile_definitions(AlphaCaribeTests PRIVATE ${ALPHA_DEFINITIONS}
        JucePlugin_Name="Alpha Caribe" ALPHA_TEST_BUILD=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(AlphaCaribeTests PRIVATE
        AlphaCaribeAssets
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()

if(ALPHA_BUILD_TESTS)
    juce_add_console_app(AlphaCaribeHostTest PRODUCT_NAME "AlphaCaribeHostTest")
    target_sources(AlphaCaribeHostTest PRIVATE tests/HostTest.cpp)
    target_compile_definitions(AlphaCaribeHostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0)
    target_link_libraries(AlphaCaribeHostTest PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
