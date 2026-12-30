# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(microphone STATIC
    source/microphone_node.cpp
    source/polar_pattern.cpp
)
add_library(SushiDSP::microphone ALIAS microphone)
target_link_libraries(microphone PUBLIC SushiDSP::sushi_dsp_core)
sushidsp_apply_optimization_flags(microphone)
sushidsp_apply_lto(microphone)
sushidsp_apply_sanitizers(microphone)
sushi_precompile_headers(microphone REUSE_FROM sushidsp_nodes_pch)
target_include_directories(microphone PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
