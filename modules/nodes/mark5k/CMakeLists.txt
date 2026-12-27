# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(mark5k STATIC
    source/mark5k.cpp
    source/mark5k_equalizer.cpp
    source/mark5k_first_channel.cpp
    source/mark5k_parameters.cpp
    source/mark5k_power.cpp
    source/mark5k_second_channel.cpp
    source/mark5k_third_channel.cpp
    source/mark5k_tone_network.cpp
)
add_library(SushiDSP::mark5k ALIAS mark5k)
target_link_libraries(mark5k PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math SushiDSP::sushi_dsp_profile)
sushidsp_apply_optimization_flags(mark5k)
sushidsp_apply_lto(mark5k)
sushidsp_apply_sanitizers(mark5k)
sushi_precompile_headers(mark5k REUSE_FROM sushidsp_nodes_pch)
target_include_directories(mark5k PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
