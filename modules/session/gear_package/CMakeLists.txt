# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(gear_package STATIC
    source/bake_check.cpp
    source/cabinet_codec.cpp
    source/gear_codec.cpp
    source/gear_design.cpp
    source/package_file.cpp
    source/program_loader.cpp
)
add_library(SushiDSP::gear_package ALIAS gear_package)
target_link_libraries(gear_package PUBLIC SushiDSP::cabinet SushiDSP::sushi_dsp_core PRIVATE SushiDSP::sushi_dsp_io nlohmann_json::nlohmann_json)
sushidsp_apply_optimization_flags(gear_package)
sushidsp_apply_lto(gear_package)
sushidsp_apply_sanitizers(gear_package)
sushi_precompile_headers(gear_package REUSE_FROM sushidsp_nodes_pch)
target_include_directories(gear_package PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
