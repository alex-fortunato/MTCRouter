cmake_minimum_required(VERSION 3.22)

project(MTCRouter VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(POLICY CMP0175)
    # JUCE 7.0.9 currently triggers a dev warning on add_custom_command(TARGET ... DEPENDS).
    # Keep OLD behavior to avoid noisy warnings with newer CMake versions.
    cmake_policy(SET CMP0175 OLD)
endif()

include(FetchContent)

# Set persistent directory for dependencies outside build folder
set(FETCHCONTENT_BASE_DIR "${CMAKE_SOURCE_DIR}/libs")

# Fetch JUCE 7.x at configure time so users don't need it pre-installed.
# If you prefer a local JUCE, set JUCE_SOURCE_DIR to skip fetch.
if (DEFINED JUCE_SOURCE_DIR)
    message(STATUS "Using local JUCE at ${JUCE_SOURCE_DIR}")
    add_subdirectory(${JUCE_SOURCE_DIR} JUCE)
else()
    message(STATUS "Fetching JUCE from GitHub (7.0.9)...")
    FetchContent_Declare(
        juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 7.0.9
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(juce)
endif()

add_subdirectory(Source)
