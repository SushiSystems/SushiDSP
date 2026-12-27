# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(triple_krown STATIC
    source/triple_krown.cpp
    source/triple_krown_clean_channel.cpp
    source/triple_krown_gain_channels.cpp
    source/triple_krown_high_channel.cpp
    source/triple_krown_loop_return.cpp
    source/triple_krown_low_channel.cpp
    source/triple_krown_parameters.cpp
    source/triple_krown_power.cpp
)
add_library(SushiDSP::triple_krown ALIAS triple_krown)
target_link_libraries(triple_krown PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math SushiDSP::sushi_dsp_profile)
sushidsp_apply_optimization_flags(triple_krown)
sushidsp_apply_lto(triple_krown)
sushidsp_apply_sanitizers(triple_krown)
sushi_precompile_headers(triple_krown REUSE_FROM sushidsp_nodes_pch)
target_include_directories(triple_krown PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
