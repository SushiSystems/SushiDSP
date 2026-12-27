# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(tubedreamer STATIC
    source/tube_dreamer.cpp
    source/tube_dreamer_parts.cpp
)
add_library(SushiDSP::tubedreamer ALIAS tubedreamer)
target_link_libraries(tubedreamer PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_log SushiDSP::sushi_dsp_math SushiDSP::sushi_dsp_profile)
sushidsp_apply_optimization_flags(tubedreamer)
sushidsp_apply_lto(tubedreamer)
sushidsp_apply_sanitizers(tubedreamer)
sushi_precompile_headers(tubedreamer REUSE_FROM sushidsp_nodes_pch)
target_include_directories(tubedreamer PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
