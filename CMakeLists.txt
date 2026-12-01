# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

cmake_minimum_required(VERSION 3.20)
project(SushiDSP VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Lets tooling type-check one file without a build: clang-tidy, editors, and agents running
# `clang -fsyntax-only` against a single translation unit.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The static libraries are linked into the CLAP module, a shared library, and into the PIE test
# programs. Those links fail on any object that is not position-independent.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(SD_ENABLE_PROFILER "Record zones, counters and device spans through SushiProfiler" ON)
set(SD_PROFILE_LEVEL 1 CACHE STRING
    "Deepest zone level compiled in: 0 none, 1 stages, 2 fine zones, 3 per-element zones")
set_property(CACHE SD_PROFILE_LEVEL PROPERTY STRINGS 0 1 2 3)

# Nothing in the test suite links SDL2, so this can be turned off to configure and run the tests
# without network access or an SDL2 build.
option(SUSHIDSP_BUILD_SDL2 "Build the SDL2 device backend and the standalone host app" ON)

# The Steinberg ASIO SDK is proprietary (accept-the-license, dual Steinberg/GPLv3) and cannot be
# committed or fetched automatically: each developer vendors it at third_party/asio/
# (gitignored). Without the SDK, or off Windows, the ASIO targets are skipped; CI never sets
# ASIO_SDK_DIR, so they are always skipped there.
set(ASIO_SDK_DIR "${CMAKE_SOURCE_DIR}/third_party/asio" CACHE PATH "Path to the Steinberg ASIO SDK")
option(SUSHIDSP_BUILD_ASIO "Build the ASIO device backend" ON)

# CI can turn the GUI off, like SDL2 and ASIO, to skip the GLFW and ImGui fetches and their build.
option(SUSHIDSP_BUILD_GUI "Build the ImGui rig GUI (applications/host_gui); needs SUSHIDSP_BUILD_SDL2" ON)
option(SUSHIDSP_BUILD_PLUGIN "Build the CLAP plugin (applications/plugin)" ON)

include(cmake/SushiDSPCompilerFlags.cmake)
sushidsp_set_runtime_and_debug_info()
include(cmake/CompilerWarnings.cmake)
include(cmake/Sanitizers.cmake)
include(cmake/SushiDSPTests.cmake)
include(cmake/SushiDSPLayers.cmake)
include(cmake/SushiDSPDependencies.cmake)
include(cmake/SushiDSPProducts.cmake)

sushidsp_find_log()
sushidsp_find_profiler()
sushidsp_add_foundation()
sushidsp_add_nodes()
sushidsp_fetch_sdl2()
sushidsp_add_devices_and_hosts()
sushidsp_provide_json()
sushidsp_add_gui()
add_subdirectory(modules/session/rig_preset)
sushidsp_add_plugin()

enable_testing()
add_subdirectory(tests)
