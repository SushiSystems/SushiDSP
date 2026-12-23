# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The rig controller and the three bricks behind it are compiled from applications/host_gui by
# source list, the way tests/CMakeLists.txt compiles them; see README.md, "Host sources".
set(SUSHIDSP_PLUGIN_HOST_DIR "${CMAKE_SOURCE_DIR}/applications/host_gui")

add_library(sushidsp_clap MODULE
    clap_entry.cpp
    clap_plugin.cpp
    clap_extensions.cpp
    rig_adapter.cpp
    parameter_routing.cpp
    startup_rig.cpp
    log_join.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/rig_controller.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/slot_graph.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/slot_store.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/rig_graph_builder.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/slot_cabinets.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/slot_rooms.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/session_timeline.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/session_recorder.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/arrangement.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/arrangement_edits.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/arrangement_history.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/lane_composition.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/recorded_takes.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/input_capture.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/take_recorder.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/take_reader.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/take_store.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/wave_peaks.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/channel_resampler.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/rig_persistence.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/project_format.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/preset_reader.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/slot_codec.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/preset_writer.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/room_codec.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/timeline_codec.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/track_palette.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/rig_shape_codec.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/gear_kind.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/rig_topology.cpp
)
# The host sources include each other by bare name and reach "ui/geometry.hpp" beside them, so
# the host's own directory has to be on the include path.
target_include_directories(sushidsp_clap PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${SUSHIDSP_PLUGIN_HOST_DIR}
)
target_compile_definitions(sushidsp_clap PRIVATE
    SUSHIDSP_PLUGIN_VERSION="${PROJECT_VERSION}"
)
target_link_libraries(sushidsp_clap PRIVATE
    SushiDSP::sushi_dsp
    SushiDSP::node_registry
    SushiDSP::tubedreamer
    SushiDSP::jmc80
    SushiDSP::rig_preset
    SushiDSP::capture
    SushiDSP::room
    SushiDSP::microphone
    nlohmann_json::nlohmann_json
    clap
)
# A CLAP host loads a file named <plugin>.clap; on every platform it is a shared library.
set_target_properties(sushidsp_clap PROPERTIES
    SUSHIDSP_LOG_STATIC ON
    OUTPUT_NAME "SushiDSP"
    PREFIX ""
    SUFFIX ".clap"
)
sushidsp_apply_optimization_flags(sushidsp_clap)
sushidsp_apply_lto(sushidsp_clap)
sushi_precompile_headers(sushidsp_clap)
