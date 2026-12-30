# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Everything but the entry point, which a module holds and the tests can then link as well.
add_library(sushidsp_plugin STATIC
    clap_extensions.cpp
    clap_plugin.cpp
    log_join.cpp
    parameter_routing.cpp
    rig_adapter.cpp
    startup_rig.cpp
)
target_include_directories(sushidsp_plugin PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# Only the source that reads the version gets it, so a new version compiles one file again.
set_source_files_properties(clap_plugin.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_PLUGIN_VERSION=\"${PROJECT_VERSION}\"")
# The rig is the host's own, from applications/host_gui; see README.md, "Host sources".
target_link_libraries(sushidsp_plugin
    PUBLIC
    sushidsp_host_rig
    SushiDSP::sushi_dsp
    clap
    PRIVATE
    SushiDSP::node_registry
)
sushidsp_apply_optimization_flags(sushidsp_plugin)
sushidsp_apply_lto(sushidsp_plugin)
sushidsp_apply_sanitizers(sushidsp_plugin)
sushi_precompile_headers(sushidsp_plugin)

add_library(sushidsp_clap MODULE clap_entry.cpp)
target_link_libraries(sushidsp_clap PRIVATE sushidsp_plugin)
# A CLAP host loads a file named <plugin>.clap; on every platform it is a shared library.
set_target_properties(sushidsp_clap PROPERTIES
    SUSHIDSP_LOG_STATIC ON
    OUTPUT_NAME "SushiDSP"
    PREFIX ""
    SUFFIX ".clap"
)
sushidsp_apply_optimization_flags(sushidsp_clap)
sushidsp_apply_lto(sushidsp_clap)
