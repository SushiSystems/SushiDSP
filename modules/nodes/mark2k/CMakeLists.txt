# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(mark2k STATIC
    source/mark2k_tone_stack.cpp
    source/mark2k.cpp
)
add_library(SushiDSP::mark2k ALIAS mark2k)
target_link_libraries(mark2k PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math SushiDSP::sushi_dsp_profile)
sushidsp_apply_optimization_flags(mark2k)
sushidsp_apply_lto(mark2k)
sushidsp_apply_sanitizers(mark2k)
sushi_precompile_headers(mark2k REUSE_FROM sushidsp_nodes_pch)
target_include_directories(mark2k PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
