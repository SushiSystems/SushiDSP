# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The host is three libraries and a small program over them, and this file alone lists its sources.
# The plugin links the first library, the tests and the benchmarks link all three.

# Gives a host library the include root its sources share, where "ui/<name>.hpp" also begins, and
# the compile policy of the rest of the product.
function(sushidsp_configure_host_library target)
    target_include_directories(${target} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    sushidsp_apply_optimization_flags(${target})
    sushidsp_apply_lto(${target})
    sushidsp_apply_sanitizers(${target})
    sushi_precompile_headers(${target})
endfunction()

# The rig: its slots, its graph and its preset files.
add_library(sushidsp_host_rig STATIC
    cabinet_shape.cpp
    file_name.cpp
    gear_kind.cpp
    gear_maker.cpp
    guarded_audio_files.cpp
    network_path.cpp
    node_edges.cpp
    preset_reader.cpp
    preset_writer.cpp
    response_library.cpp
    rig_controller.cpp
    rig_graph_builder.cpp
    rig_persistence.cpp
    rig_shape_codec.cpp
    rig_topology.cpp
    room_codec.cpp
    silent_node.cpp
    slot_cabinets.cpp
    slot_codec.cpp
    slot_graph.cpp
    slot_rooms.cpp
    slot_store.cpp
    stock_cabinets.cpp
)
sushidsp_configure_host_library(sushidsp_host_rig)
target_link_libraries(sushidsp_host_rig
    PUBLIC
    SushiDSP::sushi_dsp
    SushiDSP::capture
    SushiDSP::gear_package
    SushiDSP::gear_runtime
    SushiDSP::rig_preset
    SushiDSP::room
    nlohmann_json::nlohmann_json
    PRIVATE
    SushiDSP::microphone
    SushiDSP::node_registry
)

# The session with its files, and what the views compute without drawing.
add_library(sushidsp_host_model STATIC
    arrangement.cpp
    arrangement_edits.cpp
    arrangement_history.cpp
    audio_engine.cpp
    audio_formats.cpp
    audio_import_cache.cpp
    audio_import_queue.cpp
    capture_worker.cpp
    channel_resampler.cpp
    file_drop_queue.cpp
    gear_catalogue.cpp
    host_folders.cpp
    host_settings.cpp
    input_capture.cpp
    lane_composition.cpp
    legacy_room_migration.cpp
    master_codec.cpp
    master_strip.cpp
    mp3_decoder.cpp
    package_placing.cpp
    package_shelf.cpp
    path_rest.cpp
    pitch_tracker.cpp
    preset_library.cpp
    project_format.cpp
    project_keeper.cpp
    recorded_takes.cpp
    remembered_settings.cpp
    response_capture.cpp
    response_curve.cpp
    cabinet_fitter.cpp
    chain_editor.cpp
    mixer_editor.cpp
    open_rig.cpp
    rig_editor.cpp
    room_editor.cpp
    rig_transaction.cpp
    rig_wiring.cpp
    room_arranger.cpp
    room_shelf.cpp
    session.cpp
    session_bounce.cpp
    session_caretaker.cpp
    session_file.cpp
    session_presets.cpp
    session_project.cpp
    session_recorder.cpp
    session_renderer.cpp
    session_timeline.cpp
    take_reader.cpp
    take_recorder.cpp
    take_store.cpp
    timeline_codec.cpp
    topology_applier.cpp
    track_freezer.cpp
    track_palette.cpp
    tuner.cpp
    wave_peaks.cpp
    ui/amplifier_panels.cpp
    ui/blank_panels.cpp
    ui/cabinet_finish.cpp
    ui/cabinet_look.cpp
    ui/cabinet_model.cpp
    ui/chain_layout.cpp
    ui/clip_boxes.cpp
    ui/clip_gesture.cpp
    ui/directory_listing.cpp
    ui/effect_panels.cpp
    ui/furnishing_list.cpp
    ui/furniture_model.cpp
    ui/gear_filter.cpp
    ui/gear_lighting.cpp
    ui/head_front.cpp
    ui/head_rear.cpp
    ui/knob_math.cpp
    ui/lane_editor.cpp
    ui/lane_layout.cpp
    ui/level_text.cpp
    ui/mixer_model.cpp
    ui/musical_grid.cpp
    ui/musical_time_text.cpp
    ui/number_text.cpp
    ui/panel_library.cpp
    ui/panel_rows.cpp
    ui/patch_list.cpp
    ui/room_drop.cpp
    ui/room_model.cpp
    ui/scene_camera.cpp
    ui/scene_interaction.cpp
    ui/scene_solids.cpp
    ui/speaker_name.cpp
    ui/studio_edits.cpp
    ui/studio_flight.cpp
    ui/studio_hand.cpp
    ui/studio_plan.cpp
    ui/studio_stage.cpp
    ui/surface_layout.cpp
    ui/tap_tempo.cpp
    ui/tape_controls.cpp
    ui/timeline_scale.cpp
)
sushidsp_configure_host_library(sushidsp_host_model)
target_include_directories(sushidsp_host_model PRIVATE ${CMAKE_SOURCE_DIR}/third_party)
target_link_libraries(sushidsp_host_model
    PUBLIC
    sushidsp_host_rig
    SushiDSP::master
    PRIVATE
    SushiDSP::fet_limiter
    SushiDSP::jmc80
    SushiDSP::microphone
    SushiDSP::node_registry
    SushiDSP::program_eq
    SushiDSP::tubedreamer
)
# MP3 export is LAME's, linked dynamically.
if(TARGET mp3lame)
    target_sources(sushidsp_host_model PRIVATE mp3_encoder.cpp)
    target_link_libraries(sushidsp_host_model PRIVATE mp3lame)
    target_compile_definitions(sushidsp_host_model PRIVATE SUSHIDSP_HAVE_LAME=1)
endif()

if(NOT TARGET imgui)
    return()
endif()

# The views, which draw with ImGui and open no window.
add_library(sushidsp_host_views STATIC
    ui/arrangement_view.cpp
    ui/bake_window.cpp
    ui/bottom_bar.cpp
    ui/build_page.cpp
    ui/cabinet_curves.cpp
    ui/cabinet_page.cpp
    ui/cabinet_picture.cpp
    ui/cabinet_question.cpp
    ui/cabinet_stage.cpp
    ui/canvas.cpp
    ui/capture_window.cpp
    ui/chain_view.cpp
    ui/clip_painter.cpp
    ui/clip_window.cpp
    ui/command.cpp
    ui/control_faces.cpp
    ui/drag_payload.cpp
    ui/field_frame.cpp
    ui/file_browser.cpp
    ui/file_dialog.cpp
    ui/file_system_roots_${SUSHIDSP_PLATFORM}.cpp
    ui/fonts.cpp
    ui/furniture_tiles.cpp
    ui/gear_art.cpp
    ui/gear_bodies.cpp
    ui/gear_controls.cpp
    ui/gear_drag.cpp
    ui/gear_fronts.cpp
    ui/gear_list.cpp
    ui/gear_selector.cpp
    ui/gear_view.cpp
    ui/icons.cpp
    ui/lane_canvas.cpp
    ui/master_panel.cpp
    ui/microphone_list.cpp
    ui/microphone_picture.cpp
    ui/mixer_view.cpp
    ui/notice.cpp
    ui/number_entry.cpp
    ui/package_list.cpp
    ui/panel_switches.cpp
    ui/part_tile.cpp
    ui/project_bar.cpp
    ui/project_files.cpp
    ui/question.cpp
    ui/region.cpp
    ui/response_files.cpp
    ui/response_list.cpp
    ui/response_row.cpp
    ui/rig_lists.cpp
    ui/rig_view.cpp
    ui/room_drag.cpp
    ui/room_inspector.cpp
    ui/room_list.cpp
    ui/room_picture.cpp
    ui/room_saving.cpp
    ui/ruler.cpp
    ui/scene_painter.cpp
    ui/scroll_bar.cpp
    ui/selected_cabinet.cpp
    ui/selector_tile.cpp
    ui/settings_panel.cpp
    ui/settings_window.cpp
    ui/shell_painter.cpp
    ui/strip_controls.cpp
    ui/studio_bar.cpp
    ui/studio_painter.cpp
    ui/studio_tools.cpp
    ui/studio_view.cpp
    ui/theme.cpp
    ui/tool_window.cpp
    ui/top_bar.cpp
    ui/track_headers.cpp
    ui/track_window.cpp
    ui/tracks_commands.cpp
    ui/tracks_menus.cpp
    ui/tracks_view.cpp
    ui/tuner_view.cpp
    ui/widgets.cpp
    ui/workbench_page.cpp
    ui/workspace.cpp
)
sushidsp_configure_host_library(sushidsp_host_views)
target_link_libraries(sushidsp_host_views
    PUBLIC
    sushidsp_host_model
    imgui
    PRIVATE
    SushiDSP::fet_limiter
    SushiDSP::microphone
    SushiDSP::node_registry
    SushiDSP::program_eq
)

# The program: the window, the audio devices and main().
add_executable(sushidsp_host_gui
    main.cpp
    audio_devices.cpp
    host_window.cpp
)
find_package(OpenGL REQUIRED)
target_link_libraries(sushidsp_host_gui PRIVATE
    sushidsp_host_views
    SushiDSP::sushi_dsp_asio
    SushiDSP::sushi_dsp_sdl2
    OpenGL::GL
)
sushidsp_apply_optimization_flags(sushidsp_host_gui)
sushidsp_apply_lto(sushidsp_host_gui)

# The host resolves assets/ir/default_4x12.wav relative to its own executable, so the assets
# directory has to sit beside the binary in the build tree too. The file itself is optional
# (see assets/ir/README.md); the guard keeps a checkout without one from failing the build.
if(EXISTS "${CMAKE_SOURCE_DIR}/assets/ir")
    add_custom_command(TARGET sushidsp_host_gui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets/ir"
            "$<TARGET_FILE_DIR:sushidsp_host_gui>/assets/ir"
        COMMENT "Copying assets/ir next to sushidsp_host_gui"
    )
endif()

# The GUI bakes its fonts from assets/fonts beside its own executable; without them the window falls
# back to ImGui's built-in font.
add_custom_command(TARGET sushidsp_host_gui POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets/fonts"
        "$<TARGET_FILE_DIR:sushidsp_host_gui>/assets/fonts"
    COMMENT "Copying assets/fonts next to sushidsp_host_gui"
)

# The room's binaural path resolves assets/hrtf next to its own executable the same way. No
# measured set ships in the tree (see assets/hrtf/README.md); without one the node keeps the
# spherical-head fallback it builds for itself, so the guard costs a checkout nothing.
if(EXISTS "${CMAKE_SOURCE_DIR}/assets/hrtf")
    add_custom_command(TARGET sushidsp_host_gui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets/hrtf"
            "$<TARGET_FILE_DIR:sushidsp_host_gui>/assets/hrtf"
        COMMENT "Copying assets/hrtf next to sushidsp_host_gui"
    )
endif()

# LAME's DLL has to sit beside the executable.
if(TARGET mp3lame)
    add_custom_command(TARGET sushidsp_host_gui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:mp3lame>"
            "$<TARGET_FILE_DIR:sushidsp_host_gui>"
        COMMENT "Copying the LAME library next to sushidsp_host_gui")
endif()
