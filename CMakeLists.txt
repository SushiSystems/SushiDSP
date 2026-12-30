# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

cmake_minimum_required(VERSION 3.29)

include(cmake/SushiDSPDependencies.cmake)
sushidsp_find_sushicore_modules()
include(SushiBuild)
sushi_vcpkg_disable_applocal()
sushi_toolchain_bootstrap()

project(SushiDSP VERSION 0.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

sushi_build_policy()
sushi_pin_abi()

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

# On Windows, ASIO drivers are opened through cwASIO, which is fetched. A second backend over the
# Steinberg ASIO SDK is built beside it when a developer has put that SDK at third_party/asio/
# (gitignored): it is dual Steinberg/GPLv3 and is neither committed nor fetched, so CI has none.
option(SUSHIDSP_BUILD_ASIO "Build the ASIO backends (Windows)" ON)
option(SUSHIDSP_BUILD_STEINBERG_ASIO "Build the backend over the Steinberg ASIO SDK when ASIO_SDK_DIR has it" ON)
set(ASIO_SDK_DIR "${CMAKE_SOURCE_DIR}/third_party/asio" CACHE PATH "Path to the Steinberg ASIO SDK")

# CI can turn the GUI off, like SDL2 and ASIO, to skip the GLFW and ImGui fetches and their build.
option(SUSHIDSP_BUILD_GUI "Build the ImGui rig GUI (applications/host_gui); needs SUSHIDSP_BUILD_SDL2" ON)
option(SUSHIDSP_BUILD_PLUGIN "Build the CLAP plugin (applications/plugin)" ON)
option(SUSHIDSP_DISTRIBUTION "Build a tree `sd ship` may archive: no Steinberg ASIO SDK, no profiler, pinned libraries" OFF)

# Names the adapter files of the platform the build is for: <name>_windows.cpp, <name>_linux.cpp.
string(TOLOWER "${CMAKE_SYSTEM_NAME}" SUSHIDSP_PLATFORM)

include(cmake/SushiDSPCompilerFlags.cmake)
include(cmake/CompilerWarnings.cmake)
include(cmake/Sanitizers.cmake)
include(cmake/SushiDSPTests.cmake)
include(cmake/SushiDSPLayers.cmake)
include(cmake/SushiDSPProducts.cmake)
include(cmake/SushiDSPPackage.cmake)

sushidsp_apply_distribution()
sushidsp_find_log()
sushidsp_find_profiler()
sushidsp_add_foundation()
sushidsp_add_nodes()
sushidsp_fetch_sdl2()
sushidsp_fetch_cwasio()
sushidsp_add_devices_and_hosts()
sushidsp_provide_json()
sushidsp_add_host_gui()
add_subdirectory(modules/session/rig_preset)
add_subdirectory(modules/session/gear_package)
sushidsp_fetch_wasmtime()
add_subdirectory(modules/session/gear_runtime)
sushidsp_add_plugin()
sushidsp_add_package()

enable_testing()
add_subdirectory(tests)
sushi_vcpkg_deploy_runtime()
