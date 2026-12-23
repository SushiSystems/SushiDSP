# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(program_eq STATIC
    source/program_eq.cpp
    source/program_eq_circuit.cpp
)
add_library(SushiDSP::program_eq ALIAS program_eq)
target_link_libraries(program_eq PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_log SushiDSP::sushi_dsp_math)
sushidsp_apply_optimization_flags(program_eq)
sushidsp_apply_lto(program_eq)
sushidsp_apply_sanitizers(program_eq)
sushi_precompile_headers(program_eq REUSE_FROM sushidsp_nodes_pch)
target_include_directories(program_eq PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
