cmake_minimum_required(VERSION 3.22)

project(OHMWOOD VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

# JUCE: use a local copy if there is one (OHMWOOD_JUCE_DIR, or /Applications/JUCE on this Mac),
# otherwise download the matching release (used on Windows and CI).
set(OHMWOOD_JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout")
if(NOT OHMWOOD_JUCE_DIR AND EXISTS "/Applications/JUCE/CMakeLists.txt")
    set(OHMWOOD_JUCE_DIR "/Applications/JUCE")
endif()
if(OHMWOOD_JUCE_DIR)
    add_subdirectory(${OHMWOOD_JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.1
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(OHMWOOD_FORMATS AU VST3 Standalone)
    set(OHMWOOD_COPY TRUE)    # install into ~/Library/Audio/Plug-Ins after each build
else()
    set(OHMWOOD_FORMATS VST3 Standalone)
    set(OHMWOOD_COPY FALSE)   # Program Files needs admin rights; copy the .vst3 by hand
endif()

# Optional: where the VST3 gets copied after a build (e.g. /Library/Audio/Plug-Ins/VST3
# when ~/Library/Audio/Plug-Ins/VST3 isn't writable). Empty = JUCE's default.
set(OHMWOOD_VST3_COPY_DIR "" CACHE PATH "Folder the VST3 is copied into after building")
set(OHMWOOD_VST3_COPY_ARGS)
if(OHMWOOD_VST3_COPY_DIR)
    set(OHMWOOD_VST3_COPY_ARGS VST3_COPY_DIR "${OHMWOOD_VST3_COPY_DIR}")
endif()

juce_add_plugin(Ohmwood
    ${OHMWOOD_VST3_COPY_ARGS}
    COMPANY_NAME "Enigma Labs"
    COMPANY_WEBSITE "https://www.enigma-labs.com"
    COMPANY_EMAIL "info@enigma-labs.com"
    COMPANY_COPYRIGHT "Enigma Labs"
    PLUGIN_MANUFACTURER_CODE Ohwd
    PLUGIN_CODE Ohm1
    FORMATS ${OHMWOOD_FORMATS}
    PRODUCT_NAME "Ohmwood-EnigmaLabs"
    PLUGIN_NAME "Ohmwood"
    DESCRIPTION "Ohmwood polyphonic synthesizer by Enigma Labs"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    BUNDLE_ID com.enigmalabs.ohmwood
    COPY_PLUGIN_AFTER_BUILD ${OHMWOOD_COPY}
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

target_sources(Ohmwood PRIVATE
    src/plugin/Parameters.cpp
    src/plugin/Presets.cpp
    src/plugin/PluginProcessor.cpp
    src/plugin/PluginEditor.cpp)

target_include_directories(Ohmwood PRIVATE src)

target_compile_definitions(Ohmwood PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# Logo (SVG, wordmark already outlined) — drawn in the panel header.
juce_add_binary_data(OhmwoodAssets SOURCES resources/logo.svg)

target_link_libraries(Ohmwood
    PRIVATE
        OhmwoodAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# DSP tests (plain C++, no JUCE).
enable_testing()
add_executable(ohmwood_dsp_tests tests/dsp_tests.cpp)
target_include_directories(ohmwood_dsp_tests PRIVATE src)
add_test(NAME dsp COMMAND ohmwood_dsp_tests)

# Optional: renders the panel to a PNG (for the website and UI work).
#   cmake -B build -DOHMWOOD_TOOLS=ON && cmake --build build --target OhmwoodSnapshot
option(OHMWOOD_TOOLS "Build developer tools (panel snapshot)" OFF)
if(OHMWOOD_TOOLS)
    juce_add_console_app(OhmwoodSnapshot PRODUCT_NAME "OhmwoodSnapshot")
    target_sources(OhmwoodSnapshot PRIVATE
        tools/snapshot.cpp
        src/plugin/Parameters.cpp
        src/plugin/Presets.cpp
        src/plugin/PluginProcessor.cpp
        src/plugin/PluginEditor.cpp)
    target_include_directories(OhmwoodSnapshot PRIVATE src)
    target_compile_definitions(OhmwoodSnapshot PRIVATE
        JucePlugin_Name="Ohmwood"
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(OhmwoodSnapshot PRIVATE OhmwoodAssets juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
