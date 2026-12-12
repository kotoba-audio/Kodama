cmake_minimum_required(VERSION 3.25)

project(Kodama VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

option(KODAMA_BUILD_TESTS "Build the Catch2 test-suite" ON)

include(cmake/Dependencies.cmake)

# ---------------------------------------------------------------------------
# KodamaCore: every DSP / state / UI source, shared by the plugin and the tests
# (each of them also links the design system with kotoba_ui_add_to).
# INTERFACE library => sources are compiled into each consumer, which keeps
# JUCE's module model happy (each binary gets exactly one copy of the modules).
# ---------------------------------------------------------------------------
add_library(KodamaCore INTERFACE)

file(GLOB_RECURSE KODAMA_CORE_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/dsp/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/state/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/*.cpp)

target_sources(KodamaCore INTERFACE ${KODAMA_CORE_SOURCES})
target_include_directories(KodamaCore INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_compile_definitions(KodamaCore INTERFACE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_SILENCE_XCODE_15_LINKER_WARNING=1
    KODAMA_VERSION_STRING="${PROJECT_VERSION}")

target_link_libraries(KodamaCore INTERFACE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_recommended_config_flags)

# Kotoba Audio design system: JUCE module kotoba_ui (tokens, LookAndFeel,
# components) and its embedded fonts (Unageo, JetBrains Mono, Kotoba Kana; SIL OFL 1.1).
# Uses the sibling checkout ../DesignSystem when present, otherwise fetches it.
set(KOTOBA_DESIGN_SYSTEM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../DesignSystem" CACHE PATH "Kotoba Audio design system")
if(NOT EXISTS "${KOTOBA_DESIGN_SYSTEM_DIR}/juce/KotobaUI.cmake")
    include(FetchContent)
    FetchContent_Declare(KotobaDesignSystem GIT_REPOSITORY https://github.com/kotoba-audio/DesignSystem.git GIT_TAG main GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(KotobaDesignSystem)
    set(KOTOBA_DESIGN_SYSTEM_DIR "${kotobadesignsystem_SOURCE_DIR}")
endif()
include("${KOTOBA_DESIGN_SYSTEM_DIR}/juce/KotobaUI.cmake")

# ---------------------------------------------------------------------------
# Plugin
# ---------------------------------------------------------------------------
set(KODAMA_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND KODAMA_FORMATS AU)
endif()

juce_add_plugin(Kodama
    PRODUCT_NAME "Kodama"
    COMPANY_NAME "Kotoba Audio"
    BUNDLE_ID "com.kotobaaudio.kodama"
    PLUGIN_MANUFACTURER_CODE Ktba
    PLUGIN_CODE Kdma
    FORMATS ${KODAMA_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Delay
    AU_MAIN_TYPE kAudioUnitType_Effect
    MICROPHONE_PERMISSION_ENABLED TRUE)

# Intentional exact float comparisons (change detection) and `default:` in enum
# switches are part of the code style; everything else from JUCE's set stays on.
# Linked after juce_recommended_warning_flags so these flags come last.
add_library(KodamaWarningOverrides INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(KodamaWarningOverrides INTERFACE -Wno-float-equal -Wno-switch-enum)
endif()

target_link_libraries(Kodama PRIVATE
    KodamaCore
    juce::juce_recommended_warning_flags
    juce::juce_recommended_lto_flags
    KodamaWarningOverrides)
kotoba_ui_add_to(Kodama)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(KODAMA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
