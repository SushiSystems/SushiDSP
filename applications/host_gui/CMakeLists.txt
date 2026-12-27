# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_executable(sushidsp_host_gui
    main.cpp
    arrangement.cpp
    arrangement_edits.cpp
    arrangement_history.cpp
    audio_devices.cpp
    audio_engine.cpp
    audio_import_cache.cpp
    audio_import_queue.cpp
    channel_resampler.cpp
    file_drop_queue.cpp
    file_name.cpp
    gear_catalogue.cpp
    gear_kind.cpp
    gear_maker.cpp
    host_folders.cpp
    host_window.cpp
    input_capture.cpp
    lane_composition.cpp
    master_strip.cpp
    mp3_decoder.cpp
    pitch_tracker.cpp
    preset_library.cpp
    package_placing.cpp
    package_shelf.cpp
    project_format.cpp
    project_keeper.cpp
    recorded_takes.cpp
    rig_controller.cpp
    rig_editor.cpp
    rig_persistence.cpp
    preset_reader.cpp
    slot_codec.cpp
    preset_writer.cpp
    room_codec.cpp
    timeline_codec.cpp
    rig_shape_codec.cpp
    rig_topology.cpp
    rig_wiring.cpp
    session.cpp
    session_bounce.cpp
    session_caretaker.cpp
    session_file.cpp
    master_codec.cpp
    session_renderer.cpp
    session_presets.cpp
    session_project.cpp
    session_recorder.cpp
    session_timeline.cpp
    take_reader.cpp
    take_recorder.cpp
    take_store.cpp
    host_settings.cpp
    remembered_settings.cpp
    slot_graph.cpp
    slot_store.cpp
    rig_graph_builder.cpp
    node_edges.cpp
    silent_node.cpp
    response_curve.cpp
    response_library.cpp
    slot_cabinets.cpp
    slot_rooms.cpp
    topology_applier.cpp
    track_freezer.cpp
    track_palette.cpp
    rig_transaction.cpp
    room_arranger.cpp
    path_rest.cpp
    legacy_room_migration.cpp
    tuner.cpp
    wave_peaks.cpp
    ui/amplifier_panels.cpp
    ui/arrangement_view.cpp
    ui/bottom_bar.cpp
    ui/bake_window.cpp
    ui/blank_panels.cpp
    ui/cabinet_curves.cpp
    ui/cabinet_page.cpp
    ui/canvas.cpp
    ui/chain_layout.cpp
    ui/chain_view.cpp
    ui/clip_boxes.cpp
    ui/clip_gesture.cpp
    ui/clip_painter.cpp
    ui/command.cpp
    ui/control_faces.cpp
    ui/directory_listing.cpp
    ui/field_frame.cpp
    ui/file_browser.cpp
    ui/effect_panels.cpp
    ui/file_dialog.cpp
    ui/file_system_roots_${SUSHIDSP_PLATFORM}.cpp
    ui/fonts.cpp
    ui/furnishing_list.cpp
    ui/furniture_model.cpp
    ui/gear_art.cpp
    ui/gear_controls.cpp
    ui/gear_drag.cpp
    ui/gear_filter.cpp
    ui/gear_fronts.cpp
    ui/gear_selector.cpp
    ui/gear_view.cpp
    ui/head_front.cpp
    ui/icons.cpp
    ui/knob_math.cpp
    ui/lane_canvas.cpp
    ui/lane_editor.cpp
    ui/lane_layout.cpp
    ui/level_text.cpp
    ui/master_panel.cpp
    ui/mixer_model.cpp
    ui/mixer_view.cpp
    ui/musical_grid.cpp
    ui/musical_time_text.cpp
    ui/notice.cpp
    ui/package_list.cpp
    ui/panel_library.cpp
    ui/panel_rows.cpp
    ui/panel_switches.cpp
    ui/part_tile.cpp
    ui/patch_list.cpp
    ui/project_bar.cpp
    ui/project_files.cpp
    ui/region.cpp
    ui/response_row.cpp
    ui/rig_view.cpp
    ui/room_inspector.cpp
    ui/room_model.cpp
    ui/shell_painter.cpp
    ui/room_picture.cpp
    ui/ruler.cpp
    ui/scene_camera.cpp
    ui/scene_interaction.cpp
    ui/scene_painter.cpp
    ui/scene_solids.cpp
    ui/scroll_bar.cpp
    ui/settings_panel.cpp
    ui/settings_window.cpp
    ui/strip_controls.cpp
    ui/studio_plan.cpp
    ui/studio_bar.cpp
    ui/studio_edits.cpp
    ui/studio_hand.cpp
    ui/studio_painter.cpp
    ui/studio_stage.cpp
    ui/studio_tools.cpp
    ui/track_headers.cpp
    ui/track_inspector.cpp
    ui/tracks_commands.cpp
    ui/studio_view.cpp
    ui/surface_layout.cpp
    ui/tap_tempo.cpp
    ui/tape_controls.cpp
    ui/theme.cpp
    ui/timeline_scale.cpp
    ui/top_bar.cpp
    ui/tracks_view.cpp
    ui/tuner_view.cpp
    ui/widgets.cpp
    ui/workbench_page.cpp
    ui/workspace.cpp
)
# ui/*.cpp include their own headers as "ui/<Name>.hpp" and reach rig_controller.hpp beside them,
# so the app directory itself has to be on the include path.
target_include_directories(sushidsp_host_gui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/third_party)
find_package(OpenGL REQUIRED)
target_link_libraries(sushidsp_host_gui PRIVATE
    SushiDSP::sushi_dsp
    SushiDSP::node_registry
    SushiDSP::tubedreamer
    SushiDSP::jmc80
    SushiDSP::sushi_dsp_sdl2
    SushiDSP::sushi_dsp_asio
    SushiDSP::gear_package
    SushiDSP::gear_runtime
    SushiDSP::rig_preset
    SushiDSP::capture
    SushiDSP::program_eq
    SushiDSP::fet_limiter
    SushiDSP::master
    SushiDSP::room
    SushiDSP::microphone
    imgui
    nlohmann_json::nlohmann_json
    OpenGL::GL
)
# The GUI links the DSP core, so it takes the same ISA and LTO policy as sushidsp_host.
sushidsp_apply_optimization_flags(sushidsp_host_gui)
sushidsp_apply_lto(sushidsp_host_gui)
sushi_precompile_headers(sushidsp_host_gui)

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

# MP3 export is LAME's, linked dynamically; its DLL has to sit beside the executable.
if(SUSHIDSP_LAME_AVAILABLE)
    target_sources(sushidsp_host_gui PRIVATE mp3_encoder.cpp)
    target_link_libraries(sushidsp_host_gui PRIVATE mp3lame)
    target_compile_definitions(sushidsp_host_gui PRIVATE SUSHIDSP_HAVE_LAME=1)
    add_custom_command(TARGET sushidsp_host_gui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:mp3lame>"
            "$<TARGET_FILE_DIR:sushidsp_host_gui>"
        COMMENT "Copying the LAME library next to sushidsp_host_gui")
endif()
