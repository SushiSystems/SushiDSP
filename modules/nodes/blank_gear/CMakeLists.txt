# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(blank_gear STATIC
    source/blank_amplifier.cpp
    source/blank_gear.cpp
    source/blank_pedal.cpp
    source/program_panel.cpp
    source/run_rate.cpp
)
add_library(SushiDSP::blank_gear ALIAS blank_gear)
target_link_libraries(blank_gear PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math)
sushidsp_apply_optimization_flags(blank_gear)
sushidsp_apply_lto(blank_gear)
sushidsp_apply_sanitizers(blank_gear)
sushi_precompile_headers(blank_gear REUSE_FROM sushidsp_nodes_pch)
target_include_directories(blank_gear PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
