# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(rektifier STATIC
    source/rektifier.cpp
    source/rektifier_clean_voice.cpp
    source/rektifier_lead_voice.cpp
    source/rektifier_parameters.cpp
    source/rektifier_power.cpp
)
add_library(SushiDSP::rektifier ALIAS rektifier)
target_link_libraries(rektifier PUBLIC SushiDSP::sushi_dsp_circuits SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_math SushiDSP::sushi_dsp_profile)
sushidsp_apply_optimization_flags(rektifier)
sushidsp_apply_lto(rektifier)
sushidsp_apply_sanitizers(rektifier)
sushi_precompile_headers(rektifier REUSE_FROM sushidsp_nodes_pch)
target_include_directories(rektifier PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
