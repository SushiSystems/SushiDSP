# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(rig_preset STATIC
    source/rig_preset.cpp
)
add_library(SushiDSP::rig_preset ALIAS rig_preset)
target_link_libraries(rig_preset PUBLIC SushiDSP::sushi_dsp_core SushiDSP::node_registry PRIVATE nlohmann_json::nlohmann_json)
sushidsp_apply_optimization_flags(rig_preset)
sushidsp_apply_lto(rig_preset)
sushidsp_apply_sanitizers(rig_preset)
sushi_precompile_headers(rig_preset REUSE_FROM sushidsp_nodes_pch)
target_include_directories(rig_preset PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
