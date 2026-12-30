# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(hv4 STATIC
    source/hv4.cpp
    source/hv4_first_channel.cpp
    source/hv4_fourth_channel.cpp
    source/hv4_grid_filter.cpp
    source/hv4_lead_stage.cpp
    source/hv4_output_deck.cpp
    source/hv4_parameters.cpp
    source/hv4_power.cpp
    source/hv4_second_channel.cpp
    source/hv4_third_channel.cpp
    source/hv4_tone_stack.cpp
    source/hv4_triodes.cpp
)
add_library(SushiDSP::hv4 ALIAS hv4)
target_link_libraries(hv4 PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math SushiDSP::sushi_dsp_profile)
sushidsp_apply_optimization_flags(hv4)
sushidsp_apply_lto(hv4)
sushidsp_apply_sanitizers(hv4)
sushi_precompile_headers(hv4 REUSE_FROM sushidsp_nodes_pch)
target_include_directories(hv4 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
