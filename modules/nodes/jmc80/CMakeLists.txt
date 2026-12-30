# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(jmc80 STATIC
    source/jmc80.cpp
    source/jmc80_high_input.cpp
    source/jmc80_low_input.cpp
    source/jmc80_output_stages.cpp
    source/jmc80_parameters.cpp
    source/jmc80_power.cpp
    source/jmc_tone_stack.cpp
)
add_library(SushiDSP::jmc80 ALIAS jmc80)
target_link_libraries(jmc80 PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math SushiDSP::sushi_dsp_profile)
sushidsp_apply_optimization_flags(jmc80)
sushidsp_apply_lto(jmc80)
sushidsp_apply_sanitizers(jmc80)
sushi_precompile_headers(jmc80 REUSE_FROM sushidsp_nodes_pch)
target_include_directories(jmc80 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
