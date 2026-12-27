# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(node_registry STATIC
    source/node_registry.cpp
)
add_library(SushiDSP::node_registry ALIAS node_registry)
target_link_libraries(node_registry PUBLIC SushiDSP::sushi_dsp_core SushiDSP::tubedreamer SushiDSP::jmc80 SushiDSP::amp5051 SushiDSP::mark2k SushiDSP::hv4 SushiDSP::rektifier SushiDSP::mark5k SushiDSP::jmc90 SushiDSP::triple_krown SushiDSP::blank_gear SushiDSP::noise_gate SushiDSP::pitch_shifter SushiDSP::routing SushiDSP::dt3 SushiDSP::program_eq SushiDSP::fet_limiter SushiDSP::room SushiDSP::microphone SushiDSP::cabinet)
sushidsp_apply_optimization_flags(node_registry)
sushidsp_apply_lto(node_registry)
sushidsp_apply_sanitizers(node_registry)
sushi_precompile_headers(node_registry REUSE_FROM sushidsp_nodes_pch)
target_include_directories(node_registry PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
