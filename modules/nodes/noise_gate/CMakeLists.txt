# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(noise_gate STATIC
    source/gate_detector.cpp
    source/gate_gain.cpp
    source/noise_gate.cpp
)
add_library(SushiDSP::noise_gate ALIAS noise_gate)
target_link_libraries(noise_gate PUBLIC SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math)
sushidsp_apply_optimization_flags(noise_gate)
sushidsp_apply_lto(noise_gate)
sushidsp_apply_sanitizers(noise_gate)
sushi_precompile_headers(noise_gate REUSE_FROM sushidsp_nodes_pch)
target_include_directories(noise_gate PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
