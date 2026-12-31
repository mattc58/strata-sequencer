cmake_minimum_required(VERSION 3.24)

# Universal binary (Apple Silicon + Intel) on macOS. Must be set before project().
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")

project(StrataSequencer VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # for clangd / IDE tooling

option(STRATA_BUILD_APP   "Build the JUCE desktop app" ON)
option(STRATA_BUILD_TESTS "Build the core unit tests"  ON)

include(FetchContent)

# ---------------------------------------------------------------------------
# strata_core: the musical heart of Strata. Plain C++20, no JUCE.
# Keeping it JUCE-free means it builds in seconds, is trivially unit-testable,
# and could later be reused unchanged in an AU/VST build.
# ---------------------------------------------------------------------------
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
)
FetchContent_MakeAvailable(json)

add_library(strata_core STATIC
    Source/core/Clock.cpp
    Source/core/Sequencer.cpp
    Source/core/LayerMode.cpp
    Source/core/Euclidean.cpp
    Source/core/Scale.cpp
    Source/core/Harmony.cpp
    Source/core/Serialization.cpp
)
target_include_directories(strata_core PUBLIC Source)
target_link_libraries(strata_core PUBLIC nlohmann_json::nlohmann_json)
target_compile_options(strata_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

# ---------------------------------------------------------------------------
# The JUCE app
# ---------------------------------------------------------------------------
if(STRATA_BUILD_APP)
    # JUCE is pulled in at configure time and pinned to a release tag.
    # To use a local JUCE checkout instead (faster, works offline):
    #   cmake -B build -DFETCHCONTENT_SOURCE_DIR_JUCE=$HOME/src/JUCE
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.15
        GIT_SHALLOW    TRUE
        GIT_PROGRESS   TRUE
    )
    FetchContent_MakeAvailable(JUCE)

    juce_add_gui_app(StrataSequencer
        PRODUCT_NAME        "Strata Sequencer"
        COMPANY_NAME        "Strata"
        BUNDLE_ID           "com.strata.sequencer"
        VERSION             ${PROJECT_VERSION}
        # A standalone app on macOS needs no special entitlements for CoreMIDI.
    )

    target_sources(StrataSequencer PRIVATE
        Source/app/Main.cpp
        Source/app/MainComponent.cpp
        Source/app/LayerGrid.cpp
        Source/app/MidiOutputManager.cpp
        Source/app/PlaybackEngine.cpp
        Source/app/NoteGrid.cpp
        Source/app/NoteMenu.cpp
        Source/app/GateBars.cpp
    )

    target_compile_definitions(StrataSequencer PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:StrataSequencer,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:StrataSequencer,JUCE_VERSION>"
        JUCE_DISPLAY_SPLASH_SCREEN=0
    )

    target_link_libraries(StrataSequencer
        PRIVATE
            strata_core
            juce::juce_gui_basics
            juce::juce_audio_devices   # MIDI I/O lives here
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags
    )
endif()

# ---------------------------------------------------------------------------
# Tests (core only, no JUCE needed)
# ---------------------------------------------------------------------------
if(STRATA_BUILD_TESTS)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.16.1
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(Catch2)

    add_executable(strata_tests
        tests/EuclideanTests.cpp
        tests/ScaleTests.cpp
        tests/ClockTests.cpp
        tests/SequencerTests.cpp
        tests/SerializationTests.cpp
    )
    target_link_libraries(strata_tests PRIVATE strata_core Catch2::Catch2WithMain)

    enable_testing()
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
    include(Catch)
    catch_discover_tests(strata_tests)
endif()
