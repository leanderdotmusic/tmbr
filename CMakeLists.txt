cmake_minimum_required(VERSION 3.22)

# Single source of truth for the version. Shown in the plugin UI, the build
# script output and the release ZIP name.
project(tmbr VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # for clangd

option(TMBR_BUILD_PLUGIN "Build the JUCE plugin (VST3/AU/Standalone)" ON)
option(TMBR_BUILD_TESTS  "Build the core unit tests" ON)
option(TMBR_BUILD_TOOLS  "Build the offline renderer and benchmark" ON)

add_subdirectory(core)

if(TMBR_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(TMBR_BUILD_TOOLS)
    add_subdirectory(tools)
endif()

if(TMBR_BUILD_PLUGIN)
    include(FetchContent)
    # JUCE pinned to an exact release tag so every build uses identical framework code.
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.7
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
    add_subdirectory(plugin)
endif()
