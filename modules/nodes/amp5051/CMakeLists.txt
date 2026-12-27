# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(amp5051 STATIC
    source/amp5051.cpp
    source/amp5051_cascade.cpp
    source/amp5051_lead_voice.cpp
    source/amp5051_loop_return.cpp
    source/amp5051_parameters.cpp
    source/amp5051_power.cpp
    source/amp5051_rhythm_gain.cpp
    source/amp5051_rhythm_voice.cpp
)
add_library(SushiDSP::amp5051 ALIAS amp5051)
target_link_libraries(amp5051 PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math SushiDSP::sushi_dsp_profile)
sushidsp_apply_optimization_flags(amp5051)
sushidsp_apply_lto(amp5051)
sushidsp_apply_sanitizers(amp5051)
sushi_precompile_headers(amp5051 REUSE_FROM sushidsp_nodes_pch)
target_include_directories(amp5051 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
