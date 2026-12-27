# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
add_library(gear_runtime STATIC
    source/engine_clock.cpp
    source/program_description.cpp
    source/program_engine.cpp
    source/program_instance.cpp
    source/program_module.cpp
    source/program_runtime.cpp
    source/wasm_program.cpp
    source/wasm_program_loader.cpp
    source/wasmtime_handles.cpp
)
add_library(SushiDSP::gear_runtime ALIAS gear_runtime)
sushidsp_require_same_tier_edge(gear_runtime gear_package)
target_link_libraries(gear_runtime PUBLIC SushiDSP::gear_package PRIVATE wasmtime)
sushidsp_apply_optimization_flags(gear_runtime)
sushidsp_apply_lto(gear_runtime)
sushidsp_apply_sanitizers(gear_runtime)
sushi_precompile_headers(gear_runtime REUSE_FROM sushidsp_nodes_pch)
target_include_directories(gear_runtime PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
