# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(fet_limiter STATIC
    source/fet_limiter.cpp
    source/gain_cell.cpp
)
add_library(SushiDSP::fet_limiter ALIAS fet_limiter)
target_link_libraries(fet_limiter PUBLIC SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math)
sushidsp_apply_optimization_flags(fet_limiter)
sushidsp_apply_lto(fet_limiter)
sushidsp_apply_sanitizers(fet_limiter)
sushi_precompile_headers(fet_limiter REUSE_FROM sushidsp_nodes_pch)
target_include_directories(fet_limiter PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
