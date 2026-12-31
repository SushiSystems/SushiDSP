# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(cabinet STATIC
    source/cabinet_acoustics.cpp
    source/cabinet_alignment.cpp
    source/cabinet_build.cpp
    source/cabinet_compiler.cpp
    source/cabinet_convolver.cpp
    source/cabinet_design.cpp
    source/cabinet_field.cpp
    source/cabinet_motion.cpp
    source/cabinet_node.cpp
    source/cabinet_render.cpp
    source/cabinet_source.cpp
    source/cavity_model.cpp
    source/computed_microphone.cpp
    source/cone_model.cpp
    source/speaker_excursion.cpp
    source/speaker_model.cpp
    source/speaker_motion.cpp
    source/sphere_diffraction.cpp
    source/sushilog_cabinet_log.cpp
)
add_library(SushiDSP::cabinet ALIAS cabinet)
target_link_libraries(cabinet PUBLIC SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_io SushiDSP::sushi_dsp_log SushiDSP::sushi_dsp_math)
sushidsp_apply_optimization_flags(cabinet)
sushidsp_apply_lto(cabinet)
sushidsp_apply_sanitizers(cabinet)
sushi_precompile_headers(cabinet REUSE_FROM sushidsp_nodes_pch)
target_include_directories(cabinet PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
