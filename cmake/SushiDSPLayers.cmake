# SushiDSPLayers.cmake
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The tier order, lowest first, and the dependencies between modules of one tier. The order is
# stated once here; tools/settings.py keeps a copy, and
# tools/tests/test_layering_table.py fails when the two disagree.
set(SUSHIDSP_TIER_ORDER foundation nodes catalog session)

# Each entry is "<module>:<dependency>" for a dependency between two modules of one tier. A
# module that depends on a sibling it does not list here fails to configure.
set(SUSHIDSP_SAME_TIER_EDGES
    circuits:math
    io:math
    deconvolution:io
    deconvolution:log
    deconvolution:math
    core:io
    core:log
    core:profile
    io:log
    circuits:core
    circuits:log
    device:log
    device:profile
    benchmark_harness:profile
    device:core
    device:audio_format
    signal_measure:core
    signal_measure:math
    spice_reference:math
    circuit_blocks:core
    circuit_blocks:math
    circuit_blocks:circuits
    benchmark_harness:core
    room:microphone
    room_scenes:room
    gear_runtime:gear_package
    golden_compare:log
    log_capture:log
)

# Refuses a same-tier dependency that SUSHIDSP_SAME_TIER_EDGES does not list.
function(sushidsp_require_same_tier_edge module dependency)
    if(NOT "${module}:${dependency}" IN_LIST SUSHIDSP_SAME_TIER_EDGES)
        message(FATAL_ERROR
            "${module} depends on ${dependency}, a module of its own tier, and "
            "cmake/SushiDSPLayers.cmake does not list that edge")
    endif()
endfunction()
