# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(pitch_shifter STATIC
    source/fractional_reader.cpp
    source/lag_search.cpp
    source/onset_detector.cpp
    source/pitch_shifter.cpp
    source/splicing_shifter.cpp
)
add_library(SushiDSP::pitch_shifter ALIAS pitch_shifter)
target_link_libraries(pitch_shifter PUBLIC SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math)
sushidsp_apply_optimization_flags(pitch_shifter)
sushidsp_apply_lto(pitch_shifter)
sushidsp_apply_sanitizers(pitch_shifter)
sushi_precompile_headers(pitch_shifter REUSE_FROM sushidsp_nodes_pch)
target_include_directories(pitch_shifter PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
