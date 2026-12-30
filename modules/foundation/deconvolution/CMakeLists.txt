# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushidsp_require_same_tier_edge(deconvolution io)
sushidsp_require_same_tier_edge(deconvolution log)
sushidsp_require_same_tier_edge(deconvolution math)

add_library(sushi_dsp_deconvolution STATIC
    source/captured_response.cpp
    source/deconvolver.cpp
    source/marker.cpp
    source/recording_alignment.cpp
    source/response_finish.cpp
    source/test_tone.cpp
)
add_library(SushiDSP::sushi_dsp_deconvolution ALIAS sushi_dsp_deconvolution)
sushidsp_apply_optimization_flags(sushi_dsp_deconvolution)
sushidsp_apply_lto(sushi_dsp_deconvolution)
sushidsp_apply_warning_flags(sushi_dsp_deconvolution)
sushidsp_apply_sanitizers(sushi_dsp_deconvolution)
target_include_directories(sushi_dsp_deconvolution PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_include_directories(sushi_dsp_deconvolution PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/source)
target_link_libraries(sushi_dsp_deconvolution PUBLIC
    SushiDSP::sushi_dsp_io
    SushiDSP::sushi_dsp_log
    SushiDSP::sushi_dsp_math
)
