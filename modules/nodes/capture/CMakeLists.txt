# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_library(capture STATIC
    source/take.cpp
    source/track_recorder.cpp
    source/sushilog_capture_log.cpp
    source/recording_bus.cpp
    source/transport.cpp
    source/block_walk.cpp
    source/roll_log.cpp
    source/input_history.cpp
    source/count_in.cpp
    source/track_player.cpp
    source/take_library.cpp
    source/musical_clock.cpp
    source/vari_rate_reader.cpp
    source/metronome.cpp
    source/track_timeline.cpp
)
add_library(SushiDSP::capture ALIAS capture)
target_link_libraries(capture PUBLIC SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_io SushiDSP::sushi_dsp_log SushiDSP::sushi_dsp_math)
sushidsp_apply_optimization_flags(capture)
sushidsp_apply_lto(capture)
sushidsp_apply_sanitizers(capture)
sushi_precompile_headers(capture REUSE_FROM sushidsp_nodes_pch)
target_include_directories(capture PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
