# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(tubescreamer STATIC
    source/tube_screamer.cpp
)
add_library(SushiDSP::tubescreamer ALIAS tubescreamer)
target_link_libraries(tubescreamer PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_log SushiDSP::sushi_dsp_math SushiDSP::sushi_dsp_profile)
sushidsp_apply_optimization_flags(tubescreamer)
sushidsp_apply_lto(tubescreamer)
sushidsp_apply_sanitizers(tubescreamer)
sushi_precompile_headers(tubescreamer REUSE_FROM sushidsp_nodes_pch)
target_include_directories(tubescreamer PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
