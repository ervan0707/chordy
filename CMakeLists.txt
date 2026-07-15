cmake_minimum_required(VERSION 3.22)

# Version is normally overridden by CI (semantic-release passes -DCHORDY_VERSION).
set(CHORDY_VERSION "0.1.0" CACHE STRING "Project/plugin version")

project(Chordy VERSION ${CHORDY_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
endif()

add_subdirectory(libs/JUCE)

# ---------------------------------------------------------------------------
# Bundled built-in piano SoundFont. Not committed to git — fetched by
# scripts/fetch-soundfont.sh (CC0 sound bank) and embedded in the binary so the
# plugin never touches a loose/licensed file at runtime. See assets/SOUNDFONT-LICENSE.txt.
# ---------------------------------------------------------------------------
set(CHORDY_SOUNDFONT "${CMAKE_CURRENT_SOURCE_DIR}/assets/UprightPianoKW-small.sf2")
if(NOT EXISTS "${CHORDY_SOUNDFONT}")
    message(FATAL_ERROR
        "Bundled SoundFont missing: ${CHORDY_SOUNDFONT}\n"
        "Run scripts/fetch-soundfont.sh before configuring (it downloads the CC0 piano).")
endif()
juce_add_binary_data(ChordyData SOURCES "${CHORDY_SOUNDFONT}")

# ---------------------------------------------------------------------------
# chordy_core : framework-agnostic chord/theory logic (no JUCE). Shared by the
# plugin and the unit tests so the music logic lives in exactly one place.
# ---------------------------------------------------------------------------
add_library(chordy_core STATIC
    source/core/ChordLibrary.cpp
    source/core/ChordEngine.cpp
    source/core/Voicing.cpp
    source/core/MidiMapping.cpp
    source/core/GridModel.cpp)
target_include_directories(chordy_core PUBLIC source/core)
target_compile_features(chordy_core PUBLIC cxx_std_17)

# ---------------------------------------------------------------------------
# chordy_tests : dependency-free test runner for the core.
# ---------------------------------------------------------------------------
enable_testing()
add_executable(chordy_tests tests/CoreTests.cpp)
target_link_libraries(chordy_tests PRIVATE chordy_core)
add_test(NAME core COMMAND chordy_tests)

# ---------------------------------------------------------------------------
# Chordy : the plugin (AU / VST3 / Standalone). AU (v2) covers GarageBand & Logic.
# ---------------------------------------------------------------------------
juce_add_plugin(Chordy
    PLUGIN_MANUFACTURER_CODE Sknv
    PLUGIN_CODE Chdy
    COMPANY_NAME "sknvns"
    PRODUCT_NAME "Chordy"
    VERSION ${PROJECT_VERSION}
    BUNDLE_ID com.sknvns.chordy
    FORMATS AU VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(Chordy PRIVATE
    source/plugin/PluginProcessor.cpp
    source/plugin/PluginEditor.cpp
    source/plugin/BuiltinSynth.cpp
    source/plugin/SoundFontSynth.cpp
    source/ui/ChordCell.cpp
    source/ui/ChordGridComponent.cpp
    source/ui/ControlBar.cpp)

target_include_directories(Chordy PRIVATE source libs/tsf)

# tsf.h is third-party header-only code; don't let its warnings fail our build.
set_source_files_properties(source/plugin/SoundFontSynth.cpp
    PROPERTIES COMPILE_OPTIONS "-w")

target_compile_definitions(Chordy PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=1)

target_link_libraries(Chordy
    PRIVATE
        chordy_core
        ChordyData
        juce::juce_audio_utils
        juce::juce_audio_devices
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
