# SushiDSPProducts.cmake
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Adds the modules and applications of the tree. Each function adds one group; the root build file
# calls them in order, after the dependencies of cmake/SushiDSPDependencies.cmake.

# Adds the foundation modules and sushi_dsp, which bundles them for consumers. A consumer that
# needs one module links it directly instead. Each module declares its own sources, and each
# same-tier dependency it has is listed in cmake/SushiDSPLayers.cmake.
function(sushidsp_add_foundation)
    add_subdirectory(modules/foundation/audio_format)
    add_subdirectory(modules/foundation/circuits)
    add_subdirectory(modules/foundation/core)
    add_subdirectory(modules/foundation/deconvolution)
    add_subdirectory(modules/foundation/io)
    add_subdirectory(modules/foundation/log)
    add_subdirectory(modules/foundation/log_capture)
    add_subdirectory(modules/foundation/profile)
    add_subdirectory(modules/foundation/math)
    add_subdirectory(modules/foundation/signal_measure)
    add_subdirectory(modules/foundation/spice_reference)
    add_subdirectory(modules/foundation/circuit_blocks)
    add_subdirectory(modules/foundation/golden_compare)
    add_subdirectory(modules/foundation/regression_test)
    add_subdirectory(modules/foundation/allocation_trap)
    add_subdirectory(modules/foundation/benchmark_harness)

    add_library(sushi_dsp INTERFACE)
    add_library(SushiDSP::sushi_dsp ALIAS sushi_dsp)
    target_link_libraries(sushi_dsp INTERFACE
        SushiDSP::sushi_dsp_audio_format
        SushiDSP::sushi_dsp_circuits
        SushiDSP::sushi_dsp_core
        SushiDSP::sushi_dsp_deconvolution
        SushiDSP::sushi_dsp_io
        SushiDSP::sushi_dsp_log
        SushiDSP::sushi_dsp_math
        SushiDSP::sushi_dsp_profile
        SushiDSP::sushi_dsp_device
    )
endfunction()

# Adds the product nodes and the catalogue. They have no SDL2 dependency, and the test suite links
# them whatever SUSHIDSP_BUILD_SDL2 says. One donor PCH matches the shared compile flags and
# transitive definitions of every compiled node library so they reuse a single precompiled header.
function(sushidsp_add_nodes)
    sushi_precompile_headers_donor(sushidsp_nodes_pch LINK SushiDSP::sushi_dsp_core)
    sushidsp_apply_optimization_flags(sushidsp_nodes_pch)
    sushidsp_apply_lto(sushidsp_nodes_pch)
    sushidsp_apply_sanitizers(sushidsp_nodes_pch)

    add_subdirectory(modules/nodes/tubedreamer)
    add_subdirectory(modules/nodes/jmc80)
    add_subdirectory(modules/catalog/node_registry)
    add_subdirectory(modules/nodes/routing)
    add_subdirectory(modules/nodes/dt3)
    add_subdirectory(modules/nodes/program_eq)
    add_subdirectory(modules/nodes/fet_limiter)
    add_subdirectory(modules/nodes/amp5051)
    add_subdirectory(modules/nodes/hv4)
    add_subdirectory(modules/nodes/mark2k)
    add_subdirectory(modules/nodes/rektifier)
    add_subdirectory(modules/nodes/mark5k)
    add_subdirectory(modules/nodes/jmc90)
    add_subdirectory(modules/nodes/triple_krown)
    add_subdirectory(modules/nodes/blank_gear)
    add_subdirectory(modules/nodes/noise_gate)
    add_subdirectory(modules/nodes/pitch_shifter)
    add_subdirectory(modules/nodes/capture)
    add_subdirectory(modules/nodes/master)
    add_subdirectory(modules/nodes/room)
    add_subdirectory(modules/nodes/room_scenes)
    add_subdirectory(modules/nodes/microphone)
    add_subdirectory(modules/nodes/cabinet)
endfunction()

# Adds the device module, which builds the SDL2 and ASIO devices, and the host applications over
# them. The device module sets SUSHIDSP_ASIO_AVAILABLE in this function's scope when it built a
# backend that opens ASIO drivers; otherwise the ASIO host is skipped.
function(sushidsp_add_devices_and_hosts)
    add_subdirectory(modules/foundation/device)
    if(SUSHIDSP_BUILD_SDL2)
        add_subdirectory(applications/host)
    endif()
    if(SUSHIDSP_ASIO_AVAILABLE)
        add_subdirectory(applications/host_asio)
    else()
        message(STATUS "No ASIO backend in this build (not on Windows, or SUSHIDSP_BUILD_ASIO is off) - host_asio skipped")
    endif()
endfunction()

# Adds the host's libraries, which the plugin and the tests link, and the ImGui rig GUI over them
# with its GLFW, ImGui and LAME dependencies when SUSHIDSP_BUILD_GUI and SUSHIDSP_BUILD_SDL2 are both
# on. cmake/SushiDSPLame.cmake says why LAME is a shared library.
# A macro, because that file calls enable_language(C), which CMake refuses inside a function.
macro(sushidsp_add_host_gui)
    if(SUSHIDSP_BUILD_GUI AND NOT SUSHIDSP_BUILD_SDL2)
        message(STATUS "SUSHIDSP_BUILD_GUI needs the SDL2 device backend - GUI skipped")
    endif()
    if(SUSHIDSP_BUILD_GUI AND SUSHIDSP_BUILD_SDL2)
        sushidsp_fetch_imgui()
        include(${PROJECT_SOURCE_DIR}/cmake/SushiDSPLame.cmake)
    endif()
    add_subdirectory(applications/host_gui)
endmacro()

# Adds the CLAP plugin, and fetches CLAP for it, when SUSHIDSP_BUILD_PLUGIN is on.
function(sushidsp_add_plugin)
    if(NOT SUSHIDSP_BUILD_PLUGIN)
        return()
    endif()
    sushidsp_fetch_clap()
    add_subdirectory(applications/plugin)
endfunction()
