# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(jmc90 STATIC
    source/jmc90.cpp
    source/jmc90_boost_channel.cpp
    source/jmc90_boost_clipper.cpp
    source/jmc90_input_amplifier.cpp
    source/jmc90_inverting_amplifier.cpp
    source/jmc90_loop_return.cpp
    source/jmc90_normal_channel.cpp
    source/jmc90_normal_clipper.cpp
    source/jmc90_parameters.cpp
    source/jmc90_power.cpp
    source/jmc90_tone_deck.cpp
)
add_library(SushiDSP::jmc90 ALIAS jmc90)
target_link_libraries(jmc90 PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math SushiDSP::sushi_dsp_profile)
sushidsp_apply_optimization_flags(jmc90)
sushidsp_apply_lto(jmc90)
sushidsp_apply_sanitizers(jmc90)
sushi_precompile_headers(jmc90 REUSE_FROM sushidsp_nodes_pch)
target_include_directories(jmc90 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
