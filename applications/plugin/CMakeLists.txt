# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The rig controller and what it is built of are compiled from applications/host_gui by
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
    ${SUSHIDSP_PLUGIN_HOST_DIR}/file_name.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/gear_maker.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/rig_graph_builder.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/node_edges.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/silent_node.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/response_library.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/slot_cabinets.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/slot_rooms.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/rig_persistence.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/preset_reader.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/slot_codec.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/preset_writer.cpp
    ${SUSHIDSP_PLUGIN_HOST_DIR}/room_codec.cpp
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
# Only the source that reads the version gets it, so a new version compiles one file again.
set_source_files_properties(clap_plugin.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_PLUGIN_VERSION=\"${PROJECT_VERSION}\"")
target_link_libraries(sushidsp_clap PRIVATE
    SushiDSP::sushi_dsp
    SushiDSP::node_registry
    SushiDSP::gear_package
    SushiDSP::gear_runtime
    SushiDSP::rig_preset
    SushiDSP::capture
    SushiDSP::room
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
