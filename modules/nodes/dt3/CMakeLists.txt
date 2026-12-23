# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(dt3 STATIC
    source/dt3_analog_filters.cpp
    source/ne570_compander.cpp
    source/dt3_converter.cpp
    source/dt3_clock.cpp
    source/dt3_delay.cpp
)
add_library(SushiDSP::dt3 ALIAS dt3)
target_link_libraries(dt3 PUBLIC SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math)
sushidsp_apply_optimization_flags(dt3)
sushidsp_apply_lto(dt3)
sushidsp_apply_sanitizers(dt3)
sushi_precompile_headers(dt3 REUSE_FROM sushidsp_nodes_pch)
target_include_directories(dt3 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
