# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(master STATIC
    source/true_peak.cpp
    source/ceiling_limiter.cpp
    source/loudness_meter.cpp
)
add_library(SushiDSP::master ALIAS master)
target_link_libraries(master PUBLIC SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math)
sushidsp_apply_optimization_flags(master)
sushidsp_apply_lto(master)
sushidsp_apply_sanitizers(master)
sushi_precompile_headers(master REUSE_FROM sushidsp_nodes_pch)
target_include_directories(master PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
