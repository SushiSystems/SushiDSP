# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(dd3 STATIC
    source/dd3_analog_filters.cpp
    source/ne570_compander.cpp
    source/dd3_converter.cpp
    source/dd3_clock.cpp
    source/dd3_delay.cpp
)
add_library(SushiDSP::dd3 ALIAS dd3)
target_link_libraries(dd3 PUBLIC SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math)
sushidsp_apply_optimization_flags(dd3)
sushidsp_apply_lto(dd3)
sushidsp_apply_sanitizers(dd3)
sushi_precompile_headers(dd3 REUSE_FROM sushidsp_nodes_pch)
target_include_directories(dd3 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
