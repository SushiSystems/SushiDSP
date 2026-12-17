# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(mesa_mark2c STATIC
    source/mesa_mark2c_tone_stack.cpp
    source/mesa_mark2c.cpp
)
add_library(SushiDSP::mesa_mark2c ALIAS mesa_mark2c)
target_link_libraries(mesa_mark2c PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math SushiDSP::sushi_dsp_profile)
sushidsp_apply_optimization_flags(mesa_mark2c)
sushidsp_apply_lto(mesa_mark2c)
sushidsp_apply_sanitizers(mesa_mark2c)
sushi_precompile_headers(mesa_mark2c REUSE_FROM sushidsp_nodes_pch)
target_include_directories(mesa_mark2c PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
