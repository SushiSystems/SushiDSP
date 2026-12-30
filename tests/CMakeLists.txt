# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# ============================================================================
# SushiDSP test pipeline
#
# One binary, sushidsp_tests, built from the test files listed below. Its cases run in CTest
# shards per size, small, medium or large, read from the suite-name prefix, which also sets the
# timeout. `sd test --label <size>` selects a size. The case count of each size comes from the
# listed sources when CMake configures, so a new test file or case needs a configure.
#
# GoogleTest is resolved from an installed package (vcpkg or system) first and falls back to
# FetchContent when absent so standalone checkouts remain self-contained. A copy that only lies
# beside a program on PATH, such as a conda one, is never taken, nor one older than the pinned
# release.
# ============================================================================

cmake_minimum_required(VERSION 3.29)

find_package(GTest 1.14 CONFIG QUIET NO_SYSTEM_ENVIRONMENT_PATH)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.18.0
        EXCLUDE_FROM_ALL
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
else()
    message(STATUS "Found GTest: ${GTest_DIR}")
endif()

add_executable(sushidsp_tests
    main.cpp
    # --- Shared test support ---
    support/test_tolerance.cpp
    # --- Profiler and logging adoption ---
    applications/host_gui/test_session_renderer.cpp
    foundation/benchmark_harness/test_profiled_node.cpp
    foundation/core/test_core_counter_report.cpp
    foundation/core/compile_core_log_category.cpp
    foundation/core/compile_looped_amplifier.cpp
    foundation/core/compile_metered_node.cpp
    foundation/core/test_level_probe.cpp
    foundation/core/test_counter_poll_thread.cpp
    foundation/core/test_node_counters.cpp
    foundation/core/test_parameter_report.cpp
    foundation/core/test_rt_counter.cpp
    foundation/core/test_rt_counter_report.cpp
    foundation/device/compile_block_clock.cpp
    foundation/device/test_block_monitor.cpp
    foundation/device/test_block_server.cpp
    foundation/device/test_in_memory_block_clock.cpp
    foundation/device/test_in_memory_block_device.cpp
    foundation/device/test_steady_block_clock.cpp
    foundation/device/test_device_counter_report.cpp
    foundation/device/test_device_counters.cpp
    foundation/device/compile_device_log_category.cpp
    foundation/io/compile_io_log_category.cpp
    foundation/profile/test_profile/compile_compiled_out.cpp
    foundation/profile/test_profile/test_compiled_out.cpp
    foundation/profile/test_profile/test_zones.cpp
    foundation/profile/test_environment_reader.cpp
    foundation/profile/test_name_table.cpp
    foundation/profile/test_period_marker.cpp
    foundation/profile/test_profile_record.cpp
    foundation/profile/test_profile_run.cpp
    foundation/profile/test_profile_runtime.cpp
    foundation/profile/test_profile_session.cpp
    foundation/profile/test_sushidsp_profile_names.cpp
    nodes/hv4/test_hv4/test_profile.cpp
    nodes/jmc80/test_jmc80/test_profile.cpp
    nodes/mark2k/test_mark2k/test_profile.cpp
    nodes/amp5051/test_amp5051/test_profile.cpp
    nodes/tubedreamer/test_tube_dreamer/test_profile.cpp
    nodes/tubedreamer/compile_tubedreamer_log_category.cpp
    # --- Unit tests written for the units that had none ---
    nodes/room/compile_room_log_category.cpp
    nodes/room/test_fade_window.cpp
    nodes/room/test_stage_limits.cpp
    nodes/room/test_delay_ring.cpp
    nodes/room/test_frame_delay.cpp
    nodes/room/test_fir_filter.cpp
    nodes/room/test_diffuse_field.cpp
    nodes/room/test_cabinet_geometry.cpp
    nodes/room/compile_early_tap_set.cpp
    nodes/room/compile_fdn_design.cpp
    nodes/room/compile_modal_design.cpp
    nodes/room/test_room_host.cpp
    nodes/room/test_pair_stage.cpp
    nodes/room/test_source_stage.cpp
    nodes/room/test_direct_path.cpp
    nodes/room/test_cascade_filter.cpp
    nodes/room/test_receiver_output.cpp
    # --- Unit tests written for the units that had none ---
    nodes/capture/compile_capture_log_category.cpp
    nodes/capture/test_recording_bus.cpp
    nodes/capture/test_take.cpp
    nodes/dt3/test_wet_fifo.cpp
    nodes/hv4/test_hv4_tone_stack.cpp
    nodes/room_scenes/test_room_fixtures.cpp
    nodes/room_scenes/compile_room_ports.cpp
    # --- Unit tests written for the units that had none ---
    foundation/circuit_blocks/test_dk_block_node.cpp
    foundation/circuit_blocks/test_jmc_v1a_netlist.cpp
    foundation/spice_reference/test_spice_block_compare.cpp
    # --- Unit tests written for the units that had none ---
    foundation/signal_measure/test_render.cpp
    foundation/signal_measure/test_window.cpp
    foundation/signal_measure/test_spectrum.cpp
    foundation/signal_measure/test_thd.cpp
    foundation/signal_measure/test_frequency_response.cpp
    foundation/signal_measure/test_alias_floor.cpp
    foundation/signal_measure/test_null_test.cpp
    # --- Unit tests written for the units that had none ---
    foundation/circuits/models/test_soft_transition.cpp
    foundation/circuits/stages/test_plate_swing.cpp
    foundation/circuits/stages/test_antialiased_transfer.cpp
    foundation/circuits/stages/test_tabulated_transfer.cpp
    foundation/circuits/stages/test_power_tube_presets.cpp
    # --- Unit tests written for the units that had none ---
    foundation/math/dk/test_dense_lu.cpp
    foundation/math/dk/compile_dk_netlist.cpp
    foundation/math/dk/compile_linear_port.cpp
    foundation/math/dk/test_conductance_port.cpp
    foundation/math/dk/test_poisonable_port.cpp
    foundation/math/dk/test_in_memory_dk_counters.cpp
    foundation/math/test_halfband_coefficients.cpp
    # --- Unit tests written for the units that had none ---
    foundation/io/compile_ir.cpp
    foundation/regression_test/test_regression_test.cpp
    foundation/golden_compare/compile_golden_compare_log_category.cpp
    foundation/golden_compare/compile_golden_store.cpp
    foundation/golden_compare/test_file_golden_store.cpp
    foundation/golden_compare/test_golden_file.cpp
    foundation/golden_compare/test_in_memory_golden_store.cpp
    # --- Unit tests written for the units that had none ---
    foundation/core/test_cabinet_host.cpp
    foundation/core/test_in_memory_cabinet_host.cpp
    foundation/core/test_calibration.cpp
    foundation/core/compile_node_descriptor.cpp
    foundation/core/compile_parameter_change.cpp
    foundation/core/test_parameter_table.cpp
    foundation/core/compile_port_layout.cpp
    # --- Unit tests written for the units that had none ---
    foundation/log/test_log.cpp
    foundation/log_capture/test_log_capture.cpp
    foundation/log_capture/test_log_level_scope.cpp
    foundation/log/test_sushidsp_log_project.cpp

    # --- Core ---
    foundation/core/test_audio_device.cpp
    foundation/core/test_in_memory_audio_device.cpp
    foundation/core/test_in_memory_minimal_node.cpp
    foundation/core/test_in_memory_node.cpp
    foundation/core/test_in_memory_poll_clock.cpp
    foundation/core/test_system_poll_clock.cpp
    foundation/core/compile_poll_clock.cpp
    foundation/core/test_buffer_pool.cpp
    foundation/core/test_denormal_guard.cpp
    foundation/core/test_rig_graph/test_behaviour.cpp
    foundation/core/test_rig_graph/test_output_ports.cpp
    foundation/core/test_rig_graph/test_channels_adapt.cpp
    nodes/routing/test_sample_delay_line.cpp
    nodes/routing/test_channel_strip_node.cpp
    nodes/routing/test_stereo_strip_node.cpp
    nodes/routing/test_bus_node.cpp
    nodes/microphone/test_microphone_node.cpp
    nodes/routing/test_splitter_node.cpp
    nodes/routing/test_mixer_node.cpp
    nodes/routing/test_pan_node.cpp
    nodes/capture/test_track_recorder/test_behaviour.cpp
    nodes/capture/test_track_recorder/test_in_memory_writer.cpp
    nodes/capture/test_track_player.cpp
    applications/host_gui/test_file_drop_queue.cpp
    nodes/capture/test_transport.cpp
    nodes/capture/test_take_library.cpp
    nodes/capture/test_musical_clock.cpp
    nodes/capture/test_vari_rate_reader.cpp
    nodes/capture/test_metronome.cpp
    nodes/capture/test_track_timeline.cpp
    nodes/capture/test_block_walk.cpp
    nodes/capture/test_roll_log.cpp
    nodes/capture/test_input_history.cpp
    nodes/capture/test_count_in.cpp
    nodes/master/test_true_peak.cpp
    nodes/master/test_ceiling_limiter.cpp
    nodes/master/test_loudness_meter.cpp
    applications/host_gui/ui/test_timeline_scale.cpp
    session/gear_package/test_bake_check.cpp
    session/gear_package/test_cabinet_codec.cpp
    session/gear_package/test_gear_codec.cpp
    session/gear_package/test_gear_design.cpp
    session/gear_package/test_package_file.cpp
    session/gear_package/test_program_loader.cpp
    session/gear_runtime/compile_program_abi.cpp
    session/gear_runtime/test_program/test_rack_preamp.cpp
    session/gear_runtime/test_program/test_runner.cpp
    session/gear_runtime/test_program/test_starter_pedal.cpp
    session/gear_runtime/test_program_filters.cpp
    session/gear_runtime/test_program_math.cpp
    session/gear_runtime/module_text.cpp
    session/gear_runtime/test_program_runtime/test_baked_example.cpp
    session/gear_runtime/test_program_runtime/test_limits.cpp
    session/gear_runtime/test_program_runtime/test_loading.cpp
    session/gear_runtime/test_program_runtime/test_playing.cpp
    session/rig_preset/test_rig_preset.cpp
    session/rig_preset/test_node_catalogue.cpp
    foundation/core/test_rt_graph_slot.cpp
    foundation/core/test_rt_swap_slot.cpp
    foundation/audio_format/test_channel_selection.cpp
    catalog/node_registry/test_node_registry/test_effects_loop.cpp
    catalog/node_registry/test_node_registry/test_entries.cpp
    catalog/node_registry/test_node_registry/test_reset.cpp
    foundation/core/test_spsc_ring.cpp

    nodes/capture/test_track_recorder/test_logging.cpp
    nodes/capture/test_sushilog_capture_log.cpp
    nodes/capture/test_in_memory_capture_log.cpp
    nodes/capture/compile_capture_log.cpp
    nodes/room/test_room_node/test_logging.cpp
    applications/host_gui/ui/test_directory_listing/test_logging.cpp

    # --- Circuits ---
    foundation/circuits/models/test_silicon_diode.cpp
    foundation/circuits/models/test_triode12_ax7.cpp
    foundation/circuits/models/test_pentode_el34.cpp
    foundation/math/dk/test_dk_circuit/test_behaviour.cpp
    foundation/circuits/stages/test_triode_stage/test_dk_netlist.cpp
    foundation/math/dk/test_dk_circuit/test_op_amp.cpp
    nodes/tubedreamer/test_stiff_diode_pair_port.cpp
    nodes/tubedreamer/test_tube_dreamer_circuits/test_clip_stage.cpp
    nodes/tubedreamer/test_tube_dreamer_circuits/test_tone_stage.cpp

    # --- Circuits: stages ---
    foundation/circuits/stages/test_conducting_grid_transfer.cpp
    foundation/circuits/stages/test_triode_stage/test_behaviour.cpp
    foundation/circuits/stages/test_pentode_stage/test_behaviour.cpp
    foundation/circuits/stages/test_output_transformer_stage.cpp
    foundation/circuits/stages/test_power_supply_sag_stage.cpp
    foundation/circuits/stages/test_resonance_control.cpp
    foundation/circuits/test_fmv_tone_stack.cpp
    foundation/circuits/stages/compile_grid_conduction_law.cpp
    foundation/circuits/stages/compile_stage_transfer.cpp
    foundation/circuits/compile_circuits_log_category.cpp
    foundation/circuits/stages/test_long_tailed_pair.cpp
    foundation/circuits/stages/test_miller_input_capacitance.cpp
    foundation/circuits/stages/test_phase_inverter_presets.cpp
    foundation/circuits/test_output_safety_clamp.cpp
    foundation/circuits/test_audio_taper_pot.cpp

    # --- Products ---
    nodes/tubedreamer/test_tube_dreamer/test_behaviour.cpp
    nodes/jmc80/test_jmc_tone_stack.cpp
    nodes/jmc80/test_jmc80/test_behaviour.cpp
    nodes/cabinet/test_cabinet_alignment.cpp
    nodes/cabinet/test_cabinet_convolver.cpp
    nodes/cabinet/test_cabinet_design.cpp
    nodes/cabinet/test_cabinet_node.cpp
    nodes/cabinet/test_cabinet_render.cpp
    nodes/cabinet/test_cabinet_source.cpp
    nodes/cabinet/test_sushilog_cabinet_log.cpp
    nodes/cabinet/compile_cabinet_log.cpp
    nodes/cabinet/test_in_memory_cabinet_log.cpp
    nodes/cabinet/compile_cabinet_log_category.cpp
    nodes/amp5051/test_amp5051/test_behaviour.cpp
    nodes/hv4/test_hv4/test_behaviour.cpp
    nodes/mark2k/test_mark2k/test_behaviour.cpp

    # --- Math ---
    foundation/math/test_biquad.cpp
    foundation/math/test_fft.cpp
    foundation/math/dk/test_damped_newton_solver.cpp
    foundation/math/test_oversampler.cpp
    foundation/spice_reference/test_spice_csv.cpp
    foundation/math/test_input_spectra.cpp
    foundation/math/test_exponential_sweep.cpp
    foundation/math/test_partitioned_convolution.cpp
    foundation/math/test_response_spectra.cpp
    foundation/math/test_fractional_delay.cpp
    foundation/math/test_sinc_resampler.cpp
    foundation/math/compile_resampler_design.cpp
    foundation/math/test_resampler.cpp
    foundation/math/test_smoothed_parameter.cpp
    # --- Deconvolution ---
    foundation/deconvolution/compile_deconvolution_log_category.cpp
    foundation/deconvolution/test_captured_response.cpp
    foundation/deconvolution/test_deconvolver.cpp
    foundation/deconvolution/test_recording_alignment.cpp
    foundation/deconvolution/test_response_finish.cpp
    foundation/deconvolution/test_test_tone.cpp

    # --- IO ---
    foundation/audio_format/test_asio_sample_converter.cpp
    foundation/io/test_base64.cpp
    foundation/io/test_ir_loader.cpp
    foundation/io/test_response_conditioning.cpp
    foundation/io/test_sha256.cpp
    foundation/io/test_wav_file.cpp
    foundation/io/test_wav_writer.cpp
    foundation/io/test_audio_file_writer.cpp
    foundation/io/test_in_memory_audio_file_writer.cpp

    # --- Real-time safety ---
    foundation/allocation_trap/test_allocation_trap.cpp
    foundation/benchmark_harness/test_benchmark_harness.cpp
    foundation/benchmark_harness/test_benchmark_registry.cpp
    foundation/benchmark_harness/test_in_memory_nanosecond_clock.cpp
    foundation/benchmark_harness/test_nanosecond_clock.cpp
    foundation/benchmark_harness/test_node_benchmark.cpp
    foundation/benchmark_harness/test_reference_tone.cpp
    foundation/benchmark_harness/test_solver_counters.cpp
    foundation/core/test_audio_node.cpp
    foundation/core/test_rig_graph/test_rt_safety.cpp
    foundation/math/dk/test_dk_circuit/test_rt_safety.cpp
    nodes/tubedreamer/test_tube_dreamer/test_rt_safety.cpp
    nodes/jmc80/test_jmc80/test_rt_safety.cpp
    nodes/hv4/test_hv4/test_rt_safety.cpp
    nodes/dt3/test_dt3_delay/test_rt_safety.cpp
    nodes/capture/test_track_recorder/test_rt_safety.cpp
    nodes/room/test_room_node/test_rt_safety.cpp

    # --- Host diagnostics ---
    applications/host/test_sine_tone_node.cpp
    ${CMAKE_SOURCE_DIR}/applications/host/sine_tone_node.cpp
    applications/host_gui/test_rig_controller/test_chain.cpp
    applications/host_gui/test_rig_controller/test_bypass.cpp
    applications/host_gui/test_rig_controller/test_switched_off.cpp
    applications/host_gui/test_rig_controller/test_effects_loop.cpp
    applications/host_gui/test_rig_controller/test_gear.cpp
    applications/host_gui/test_rig_controller/test_preset.cpp
    applications/host_gui/test_rig_controller/test_cabinet.cpp
    applications/host_gui/test_rig_controller/test_room.cpp
    applications/host_gui/test_rig_controller/test_logging.cpp
    applications/host_gui/test_session_timeline.cpp
    applications/host_gui/test_arrangement.cpp
    applications/host_gui/test_arrangement_edits.cpp
    applications/host_gui/test_arrangement_history.cpp
    applications/host_gui/test_file_name.cpp
    applications/host_gui/test_input_capture.cpp
    applications/host_gui/test_lane_composition.cpp
    applications/host_gui/test_master_strip.cpp
    applications/host_gui/test_project_format.cpp
    applications/host_gui/test_project_keeper.cpp
    applications/host_gui/test_recorded_takes.cpp
    applications/host_gui/test_session_recorder.cpp
    applications/host_gui/test_take_reader.cpp
    applications/host_gui/test_take_recorder.cpp
    applications/host_gui/test_take_store.cpp
    applications/host_gui/test_track_freezer.cpp
    applications/host_gui/test_wave_peaks.cpp
    applications/host_gui/compile_arrangement_desk.cpp
    applications/host_gui/compile_audio_devices.cpp
    applications/host_gui/compile_audio_levels.cpp
    applications/host_gui/compile_cabinet_desk.cpp
    applications/host_gui/compile_cabinet_sound.cpp
    applications/host_gui/compile_chain_edits.cpp
    applications/host_gui/compile_clip_lanes.cpp
    applications/host_gui/compile_effects_loop_ports.cpp
    applications/host_gui/compile_freeze_desk.cpp
    applications/host_gui/compile_host_gui_log_category.cpp
    applications/host_gui/compile_master_desk.cpp
    applications/host_gui/compile_mixer_desk.cpp
    applications/host_gui/compile_preset_format.cpp
    applications/host_gui/compile_project_desk.cpp
    applications/host_gui/compile_resting_stage.cpp
    applications/host_gui/compile_rig_presets.cpp
    applications/host_gui/compile_room_edits.cpp
    applications/host_gui/compile_slot_settings.cpp
    applications/host_gui/compile_slot_snapshot.cpp
    applications/host_gui/compile_take_desk.cpp
    applications/host_gui/compile_tape_deck.cpp
    applications/host_gui/compile_track_list.cpp
    applications/host_gui/test_host_settings.cpp
    applications/host_gui/test_legacy_room_migration.cpp
    applications/host_gui/test_path_rest.cpp
    applications/host_gui/test_preset_reader.cpp
    applications/host_gui/test_preset_writer.cpp
    applications/host_gui/test_remembered_settings.cpp
    applications/host_gui/test_node_edges.cpp
    applications/host_gui/test_rig_graph_builder.cpp
    applications/host_gui/test_silent_node.cpp
    applications/host_gui/test_rig_persistence.cpp
    applications/host_gui/test_rig_shape.cpp
    applications/host_gui/test_rig_transaction.cpp
    applications/host_gui/test_room_arranger.cpp
    applications/host_gui/test_room_codec.cpp
    applications/host_gui/test_session_presets.cpp
    applications/host_gui/test_session_project.cpp
    applications/host_gui/test_response_curve.cpp
    applications/host_gui/test_response_library.cpp
    applications/host_gui/test_slot_cabinets.cpp
    applications/host_gui/test_slot_codec.cpp
    applications/host_gui/test_slot_graph.cpp
    applications/host_gui/test_slot_rooms.cpp
    applications/host_gui/test_slot_store.cpp
    applications/host_gui/test_timeline_codec.cpp
    applications/host_gui/test_track_palette.cpp
    applications/host_gui/ui/compile_page.cpp
    applications/host_gui/ui/compile_scene_model.cpp
    applications/host_gui/ui/compile_studio_selection.cpp
    applications/host_gui/ui/compile_timeline_look.cpp
    applications/host_gui/ui/test_clip_boxes.cpp
    applications/host_gui/ui/test_clip_gesture.cpp
    applications/host_gui/ui/test_falling_level.cpp
    applications/host_gui/ui/test_lane_editor.cpp
    applications/host_gui/ui/test_lane_layout.cpp
    applications/host_gui/ui/test_musical_grid.cpp
    applications/host_gui/ui/test_tape_controls.cpp
    applications/host_gui/ui/test_geometry.cpp
    applications/host_gui/ui/test_scene_interaction.cpp
    applications/host_gui/ui/test_studio_edits.cpp
    applications/host_gui/ui/test_studio_hand.cpp
    applications/host_gui/ui/test_studio_stage.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/arrangement.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/arrangement_edits.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/arrangement_history.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/file_name.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/input_capture.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/lane_composition.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/master_strip.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/project_format.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/project_keeper.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/recorded_takes.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/session_recorder.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/take_reader.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/take_recorder.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/take_store.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/track_freezer.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/wave_peaks.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/session_presets.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/session_project.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/host_settings.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/remembered_settings.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/track_palette.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/studio_edits.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/studio_hand.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/studio_stage.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/rig_controller.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/slot_graph.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/slot_store.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/rig_graph_builder.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/node_edges.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/silent_node.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/response_curve.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/response_library.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/slot_cabinets.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/slot_rooms.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/session_timeline.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/rig_persistence.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/preset_reader.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/slot_codec.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/preset_writer.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/room_codec.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/timeline_codec.cpp
    applications/plugin/test_rig_adapter.cpp
    applications/plugin/test_parameter_routing.cpp
    applications/plugin/test_rig_parameter.cpp
    applications/plugin/test_log_join.cpp
    ${CMAKE_SOURCE_DIR}/applications/plugin/log_join.cpp
    ${CMAKE_SOURCE_DIR}/applications/plugin/rig_adapter.cpp
    ${CMAKE_SOURCE_DIR}/applications/plugin/parameter_routing.cpp
    applications/host_gui/test_session.cpp
    applications/host_gui/test_session_file.cpp
    applications/host_gui/test_master_codec.cpp
    applications/host_gui/test_session_bounce.cpp
    applications/host_gui/test_session_caretaker.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/session.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/session_renderer.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/session_file.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/master_codec.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/session_bounce.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/session_caretaker.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/file_drop_queue.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/mp3_decoder.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/channel_resampler.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/audio_import_cache.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/audio_import_queue.cpp
    applications/host_gui/test_rig_topology.cpp
    applications/host_gui/test_rig_wiring.cpp
    applications/host_gui/test_rig_shape_codec.cpp
    applications/host_gui/test_rig_editor.cpp
    applications/host_gui/test_gear_catalogue.cpp
    applications/host_gui/test_pitch_tracker.cpp
    applications/host_gui/test_preset_library.cpp
    applications/host_gui/test_audio_engine.cpp
    applications/host_gui/test_gain_ramp.cpp
    applications/host_gui/test_gear_kind.cpp
    applications/host_gui/compile_gear_desk.cpp
    applications/host_gui/test_gear_maker.cpp
    applications/host_gui/test_package_placing.cpp
    applications/host_gui/test_package_shelf.cpp
    applications/host_gui/test_host_folders.cpp
    applications/host_gui/test_tuner.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/host_folders.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/gear_kind.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/gear_maker.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/package_placing.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/package_shelf.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/gear_catalogue.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/rig_shape_codec.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/rig_wiring.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/rig_editor.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/pitch_tracker.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/tuner.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/preset_library.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/audio_engine.cpp
    applications/host_gui/ui/test_mixer_model.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/mixer_model.cpp
    applications/host_gui/ui/test_scene_camera.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/scene_camera.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/scene_interaction.cpp
    applications/host_gui/ui/test_scene_solids.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/scene_solids.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/rig_topology.cpp
    applications/host_gui/test_topology_applier.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/topology_applier.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/rig_transaction.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/room_arranger.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/path_rest.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/legacy_room_migration.cpp

    # --- host_gui view layer ---
    # Only the ImGui-free units are compiled here: sushidsp_tests does not link imgui, and
    # the imgui target only exists when SUSHIDSP_BUILD_GUI is ON.
    applications/host_gui/ui/test_knob_math.cpp
    applications/host_gui/ui/compile_amplifier_panels.cpp
    applications/host_gui/ui/compile_effect_panels.cpp
    applications/host_gui/ui/test_blank_panels.cpp
    applications/host_gui/ui/test_head_front.cpp
    applications/host_gui/ui/test_panel_library.cpp
    applications/host_gui/ui/test_panel_rows.cpp
    applications/host_gui/ui/test_directory_listing/test_behaviour.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/knob_math.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/amplifier_panels.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/effect_panels.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/blank_panels.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/head_front.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/panel_library.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/panel_rows.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/directory_listing.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/timeline_scale.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/clip_boxes.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/clip_gesture.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/lane_editor.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/lane_layout.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/musical_grid.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/tape_controls.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/tap_tempo.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/musical_time_text.cpp
    applications/host_gui/ui/test_chain_layout.cpp
    applications/host_gui/ui/test_studio_plan.cpp
    applications/host_gui/ui/test_surface_layout.cpp
    applications/host_gui/ui/test_furniture_model.cpp
    applications/host_gui/ui/test_room_model.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/furniture_model.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/room_model.cpp
    applications/host_gui/ui/test_gear_filter.cpp
    applications/host_gui/ui/test_level_text.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/chain_layout.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/studio_plan.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/surface_layout.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/gear_filter.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/level_text.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/furnishing_list.cpp
    ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/patch_list.cpp

    # --- DT-3 ---
    nodes/dt3/test_dt3_analog_filters.cpp
    nodes/dt3/test_ne570_compander.cpp
    nodes/dt3/test_dt3_converter.cpp
    nodes/fet_limiter/test_fet_limiter.cpp
    nodes/fet_limiter/test_gain_cell.cpp
    nodes/program_eq/compile_program_eq_log_category.cpp
    nodes/program_eq/test_program_eq.cpp
    nodes/program_eq/test_program_eq_circuit.cpp
    nodes/dt3/test_dt3_clock.cpp
    nodes/dt3/test_dt3_delay/test_behaviour.cpp
    nodes/room/test_band_response.cpp
    nodes/room/test_materials.cpp
    nodes/room/test_furniture.cpp
    nodes/room/test_air_absorption.cpp
    nodes/room/test_medium_absorption.cpp
    nodes/room/test_band_response_fit.cpp
    nodes/room/test_cabinet_directivity.cpp
    nodes/room/test_microphone_model.cpp
    nodes/room/test_room_scene/test_records.cpp
    nodes/room/test_crossover_pair.cpp
    nodes/room/test_hrtf_set.cpp
    nodes/room/test_ambisonic_encoder.cpp
    nodes/room/test_room_scene/test_behaviour.cpp
    nodes/room/test_room_scene/test_furnishings.cpp
    nodes/room/test_starter_scene.cpp
    nodes/room/test_room_preset.cpp
    applications/host_gui/ui/test_furnishing_list.cpp
    applications/host_gui/ui/test_patch_list.cpp
    nodes/room/test_built_room_loss/test_motus_reference.cpp
    nodes/room/test_built_room_loss/test_bras_reference.cpp
    nodes/room/test_early_reflection_renderer.cpp
    nodes/room/test_late_reverb.cpp
    nodes/room/test_modal_bank.cpp
    nodes/room/test_spherical_head_hrtf.cpp
    nodes/room/test_spherical_head_cache.cpp
    nodes/room/test_hrtf_set_loader.cpp
    nodes/room/test_binaural_decoder.cpp
    nodes/room/test_eyring_decay.cpp
    nodes/room/test_image_source_solver.cpp
    nodes/room/test_late_reverb_design.cpp
    nodes/room/test_modal_solver.cpp
    nodes/room/test_room_render_set.cpp
    nodes/room/test_room_profile_sink.cpp
    nodes/room/test_room_node/test_publication.cpp
    nodes/room/test_room_node/test_first_order_taps.cpp
    nodes/room/test_room_node/test_render_set_edits.cpp
    nodes/room/test_room_node/test_crossfade.cpp
    nodes/room/test_room_node/test_standing_waves.cpp
    nodes/room/test_room_node/test_seam.cpp
    nodes/room/test_room_node/test_microphone.cpp
    nodes/room/test_room_node/test_ears.cpp
    nodes/room/test_room_node/test_measured_hrtf.cpp
    nodes/room/test_room_node/test_unread_ports.cpp
    nodes/room/test_environment_render_set.cpp
    nodes/room/test_room_arrangement.cpp
    nodes/room/test_driver_field.cpp
    nodes/room/test_furnishing_field.cpp
    applications/host_gui/test_channel_resampler.cpp
    applications/host_gui/test_audio_import_cache.cpp
    applications/host_gui/test_source_stat.cpp
    applications/host_gui/test_audio_files.cpp
    applications/host_gui/test_text_files.cpp
    applications/host_gui/test_hrtf_files.cpp
    applications/host_gui/test_audio_import_queue.cpp
    applications/host_gui/test_audio_importer.cpp
    applications/host_gui/ui/test_tap_tempo.cpp
    applications/host_gui/ui/test_musical_time_text.cpp
    nodes/dt3/test_dt3_delay/test_acceptance.cpp
    foundation/circuits/test_knob_tracker.cpp
    foundation/circuits/test_potentiometer_taper.cpp
    foundation/circuits/test_stepped_network.cpp
    foundation/circuits/compile_linear_network.cpp
    foundation/circuits/test_diode_clipped_network.cpp
    foundation/circuits/test_slider_bus_equalizer.cpp
    foundation/circuits/test_speaker_feedback_loop.cpp
    foundation/circuits/stages/test_triode_operating_point.cpp
    foundation/circuits/stages/test_biased_triode_stage.cpp
    foundation/circuits/stages/test_plate_feedback_triode_stage.cpp
    foundation/circuits/stages/test_cathode_follower.cpp
    foundation/circuits/stages/test_long_tailed_pair_circuit.cpp
    foundation/circuits/networks/test_absent_parts.cpp
    foundation/circuits/networks/test_first_order_impedance.cpp
    foundation/circuits/networks/test_coupled_divider.cpp
    foundation/circuits/networks/test_gain_control.cpp
    foundation/circuits/networks/test_master_control.cpp
    foundation/circuits/networks/test_series_impedance.cpp
    foundation/circuits/networks/test_loaded_tone_stack.cpp
    foundation/circuits/models/test_diode_kind.cpp
    foundation/circuits/models/test_koren_triode.cpp
    foundation/circuits/models/test_power_tube_kind.cpp
    foundation/circuits/models/test_triode_kind.cpp
    foundation/circuits/amplifier/compile_host_rate_stage.cpp
    foundation/circuits/amplifier/test_drawn_triode.cpp
    foundation/circuits/amplifier/test_amplifier_bench.cpp
    foundation/circuits/amplifier/test_amplifier_inserts.cpp
    foundation/circuits/amplifier/test_fitted_parts.cpp
    foundation/circuits/amplifier/test_gear_bench.cpp
    foundation/circuits/amplifier/test_master_section.cpp
    foundation/circuits/amplifier/test_open_loop_power_amplifier.cpp
    foundation/circuits/amplifier/test_program_slot.cpp
    foundation/circuits/amplifier/test_program_stage.cpp
    foundation/circuits/amplifier/test_power_tube_change.cpp
    foundation/circuits/amplifier/test_program_knobs.cpp
    foundation/circuits/amplifier/test_panel_stage.cpp
    foundation/circuits/amplifier/test_panel_stage_selector.cpp
    foundation/circuits/amplifier/test_power_amplifier.cpp
    foundation/circuits/amplifier/test_amplifier_chain.cpp
    foundation/core/test_parameter_bank.cpp
    foundation/core/compile_gear_modification.cpp
    foundation/core/compile_gear_program.cpp
    foundation/core/compile_modifiable_gear.cpp
    foundation/core/compile_program_fronted_gear.cpp
    foundation/core/test_bench_built_gear.cpp
    foundation/core/test_part_bench.cpp
    foundation/core/test_part_group.cpp
    foundation/core/test_chained_amplifier_node.cpp
    nodes/hv4/test_hv4/test_channels.cpp
    nodes/jmc80/test_jmc80/test_inputs.cpp
    nodes/jmc90/test_jmc90/test_behaviour.cpp
    nodes/jmc90/test_jmc90/test_profile.cpp
    nodes/mark5k/test_mark5k/test_behaviour.cpp
    nodes/mark5k/test_mark5k/test_profile.cpp
    nodes/rektifier/test_rektifier/test_behaviour.cpp
    nodes/rektifier/test_rektifier/test_profile.cpp
    nodes/triple_krown/test_triple_krown/test_behaviour.cpp
    nodes/triple_krown/test_triple_krown/test_profile.cpp
    catalog/node_registry/test_node_registry/test_modifications.cpp
    nodes/blank_gear/test_blank_amplifier.cpp
    nodes/blank_gear/test_blank_gear.cpp
    nodes/blank_gear/test_blank_pedal.cpp
    nodes/noise_gate/test_noise_gate.cpp
    nodes/pitch_shifter/test_pitch_shifter.cpp

    # --- Regression ---
    nodes/dt3/test_dt3_delay/test_output.cpp
    nodes/tubedreamer/test_tube_dreamer/test_output.cpp
    nodes/jmc80/test_jmc80/test_output.cpp
    nodes/amp5051/test_amp5051/test_output.cpp
    nodes/hv4/test_hv4/test_output.cpp
    nodes/mark2k/test_mark2k/test_output.cpp
    nodes/jmc90/test_jmc90/test_output.cpp
    nodes/mark5k/test_mark5k/test_output.cpp
    nodes/rektifier/test_rektifier/test_output.cpp
    nodes/triple_krown/test_triple_krown/test_output.cpp
    foundation/circuits/stages/test_triode_stage/test_output.cpp
    foundation/circuits/stages/test_pentode_stage/test_output.cpp
)

target_compile_definitions(sushidsp_tests PRIVATE
    SUSHIDSP_SPICE_DIR="${CMAKE_SOURCE_DIR}/docs/reference/spice"
)
# tests/ is an include root, so a test reaches the shared helpers as "support/<name>.hpp".
target_include_directories(sushidsp_tests PRIVATE ${CMAKE_SOURCE_DIR}/tests)
# The sushicore package's test support folder, so a test reaches its tolerance helper as "tolerance.hpp".
sushi_test_support(sushidsp_tests)
target_include_directories(sushidsp_tests PRIVATE ${CMAKE_SOURCE_DIR}/applications/host)
target_include_directories(sushidsp_tests PRIVATE ${CMAKE_SOURCE_DIR}/applications/host_gui)
target_include_directories(sushidsp_tests PRIVATE ${CMAKE_SOURCE_DIR}/applications/plugin)
target_include_directories(sushidsp_tests PRIVATE ${CMAKE_SOURCE_DIR}/third_party)
# An example program is one file a person compiles, so its test includes that file.
target_include_directories(sushidsp_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/modules/session/gear_runtime/programs)
target_link_libraries(sushidsp_tests PRIVATE
    SushiDSP::sushi_dsp
    SushiDSP::tubedreamer
    SushiDSP::jmc80
    SushiDSP::cabinet
    SushiDSP::amp5051
    SushiDSP::hv4
    SushiDSP::mark2k
    SushiDSP::jmc90
    SushiDSP::mark5k
    SushiDSP::rektifier
    SushiDSP::triple_krown
    SushiDSP::blank_gear
    SushiDSP::noise_gate
    SushiDSP::pitch_shifter
    SushiDSP::dt3
    SushiDSP::program_eq
    SushiDSP::fet_limiter
    SushiDSP::master
    SushiDSP::node_registry
    SushiDSP::routing
    SushiDSP::capture
    SushiDSP::room
    SushiDSP::microphone
    SushiDSP::gear_package
    SushiDSP::gear_runtime
    wasmtime
    SushiDSP::rig_preset
    SushiDSP::sushi_dsp_signal_measure
    SushiDSP::sushi_dsp_spice_reference
    SushiDSP::sushi_dsp_circuit_blocks
    SushiDSP::sushi_dsp_golden_compare
    SushiDSP::sushi_dsp_log_capture
    SushiDSP::sushi_dsp_regression_test
    SushiDSP::sushi_dsp_allocation_trap
    SushiDSP::sushi_dsp_benchmark_harness
    SushiDSP::sushi_dsp_profile
    SushiDSP::room_scenes
    GTest::gtest
    # Known limitation: nlohmann_json::nlohmann_json is only available here because
    # enable_testing()/add_subdirectory(tests) in the root CMakeLists.txt runs after the
    # SUSHIDSP_BUILD_GUI block, which FetchContent_MakeAvailable(json)s it. If a future
    # developer configures with SUSHIDSP_BUILD_GUI OFF, this target fails to configure.
    # Out of scope to fix here: every other opt-in module (SDL2, ASIO) already has the
    # compiled unconditionally into sushidsp_tests regardless of SUSHIDSP_BUILD_SDL2.
    nlohmann_json::nlohmann_json
)
# The SDL2 device test drives the dummy audio driver through the real backend.
if(SUSHIDSP_BUILD_SDL2)
    target_sources(sushidsp_tests PRIVATE foundation/device/test_sdl2_audio_device.cpp)
    target_link_libraries(sushidsp_tests PRIVATE SushiDSP::sushi_dsp_sdl2)
endif()

# The plug-in tests compile the plug-in's sources the way the host tests compile the host's.
if(SUSHIDSP_BUILD_PLUGIN)
    target_sources(sushidsp_tests PRIVATE
        applications/plugin/test_clap_boundary.cpp
        applications/plugin/test_clap_extensions.cpp
        applications/plugin/test_clap_plugin.cpp
        applications/plugin/compile_plugin_log_category.cpp
        applications/plugin/test_startup_rig.cpp
        ${CMAKE_SOURCE_DIR}/applications/plugin/clap_extensions.cpp
        ${CMAKE_SOURCE_DIR}/applications/plugin/clap_plugin.cpp
        ${CMAKE_SOURCE_DIR}/applications/plugin/startup_rig.cpp)
    set_source_files_properties(${CMAKE_SOURCE_DIR}/applications/plugin/clap_plugin.cpp PROPERTIES
        COMPILE_DEFINITIONS "SUSHIDSP_PLUGIN_VERSION=\"${PROJECT_VERSION}\"")
    target_link_libraries(sushidsp_tests PRIVATE clap)
endif()

# The ASIO device is tested against a driver in memory, so these need no library and no hardware.
target_sources(sushidsp_tests PRIVATE
    foundation/device/compile_asio_backend.cpp
    foundation/device/compile_asio_driver.cpp
    foundation/device/compile_asio_driver_listener.cpp
    foundation/device/compile_asio_driver_types.cpp
    foundation/device/test_asio_audio_device.cpp
    foundation/device/test_asio_backends.cpp
    foundation/device/test_asio_callback_router.cpp
    foundation/device/test_asio_driver_catalogue.cpp)
target_link_libraries(sushidsp_tests PRIVATE SushiDSP::sushi_dsp_asio)

# The views' tests draw into ImGui's draw lists; they open no window and need no graphics driver.
if(TARGET imgui)
    target_sources(sushidsp_tests PRIVATE
        applications/host_gui/compile_host_window.cpp
        applications/host_gui/ui/compile_tracks_desks.cpp
        applications/host_gui/ui/test_arrangement_view.cpp
        applications/host_gui/ui/test_bake_window.cpp
        applications/host_gui/ui/test_bottom_bar.cpp
        applications/host_gui/ui/test_canvas.cpp
        applications/host_gui/ui/test_chain_view.cpp
        applications/host_gui/ui/test_clip_painter.cpp
        applications/host_gui/ui/test_command.cpp
        applications/host_gui/ui/test_control_faces.cpp
        applications/host_gui/ui/test_field_frame.cpp
        applications/host_gui/ui/test_file_browser.cpp
        applications/host_gui/ui/test_file_dialog.cpp
        applications/host_gui/ui/test_file_system_roots.cpp
        applications/host_gui/ui/test_fonts.cpp
        applications/host_gui/ui/test_gear_art.cpp
        applications/host_gui/ui/test_gear_controls.cpp
        applications/host_gui/ui/test_gear_drag.cpp
        applications/host_gui/ui/test_gear_fronts.cpp
        applications/host_gui/ui/test_gear_selector.cpp
        applications/host_gui/ui/test_gear_view.cpp
        applications/host_gui/ui/test_icons.cpp
        applications/host_gui/ui/test_lane_canvas.cpp
        applications/host_gui/ui/test_master_panel.cpp
        applications/host_gui/ui/test_mixer_view.cpp
        applications/host_gui/ui/test_notice.cpp
        applications/host_gui/ui/test_package_list.cpp
        applications/host_gui/ui/test_panel_switches.cpp
        applications/host_gui/ui/test_part_tile.cpp
        applications/host_gui/ui/test_project_bar.cpp
        applications/host_gui/ui/test_project_files.cpp
        applications/host_gui/ui/test_region.cpp
        applications/host_gui/ui/test_cabinet_curves.cpp
        applications/host_gui/ui/test_cabinet_page.cpp
        applications/host_gui/ui/test_response_row.cpp
        applications/host_gui/ui/test_rig_view.cpp
        applications/host_gui/ui/test_room_inspector.cpp
        applications/host_gui/ui/test_room_picture.cpp
        applications/host_gui/ui/test_ruler.cpp
        applications/host_gui/ui/test_scene_painter.cpp
        applications/host_gui/ui/test_scroll_bar.cpp
        applications/host_gui/ui/test_settings_panel.cpp
        applications/host_gui/ui/test_settings_window.cpp
        applications/host_gui/ui/test_shell_painter.cpp
        applications/host_gui/ui/test_strip_controls.cpp
        applications/host_gui/ui/test_studio_bar.cpp
        applications/host_gui/ui/test_studio_painter.cpp
        applications/host_gui/ui/test_studio_tools.cpp
        applications/host_gui/ui/test_studio_view.cpp
        applications/host_gui/ui/test_text_field.cpp
        applications/host_gui/ui/test_theme.cpp
        applications/host_gui/ui/test_top_bar.cpp
        applications/host_gui/ui/test_track_headers.cpp
        applications/host_gui/ui/test_track_inspector.cpp
        applications/host_gui/ui/test_tracks_commands.cpp
        applications/host_gui/ui/test_tracks_view.cpp
        applications/host_gui/ui/test_tuner_view.cpp
        applications/host_gui/ui/test_widgets.cpp
        applications/host_gui/ui/test_workbench_page.cpp
        applications/host_gui/ui/test_workspace.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/arrangement_view.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/bake_window.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/bottom_bar.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/canvas.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/chain_view.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/clip_painter.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/command.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/control_faces.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/field_frame.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/file_browser.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/file_dialog.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/file_system_roots_${SUSHIDSP_PLATFORM}.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/fonts.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/gear_art.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/gear_controls.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/gear_drag.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/gear_fronts.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/gear_selector.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/gear_view.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/icons.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/lane_canvas.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/master_panel.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/mixer_view.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/notice.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/package_list.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/panel_switches.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/part_tile.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/project_bar.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/project_files.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/region.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/response_row.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/cabinet_curves.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/cabinet_page.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/rig_view.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/room_inspector.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/room_picture.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/ruler.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/scene_painter.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/scroll_bar.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/settings_panel.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/settings_window.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/shell_painter.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/strip_controls.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/studio_bar.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/studio_painter.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/studio_tools.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/studio_view.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/theme.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/top_bar.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/track_headers.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/track_inspector.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/tracks_commands.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/tracks_view.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/tuner_view.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/widgets.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/workbench_page.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/ui/workspace.cpp)
    target_link_libraries(sushidsp_tests PRIVATE imgui)
    set_source_files_properties(applications/host_gui/ui/test_fonts.cpp PROPERTIES COMPILE_DEFINITIONS
        "SUSHIDSP_FONT_DIR=\"${CMAKE_SOURCE_DIR}/assets/fonts\"")
endif()

# The MP3 tests need LAME, whose library has to sit beside the test program.
if(TARGET mp3lame)
    target_sources(sushidsp_tests PRIVATE
        applications/host_gui/test_mp3_decoder.cpp
        applications/host_gui/test_mp3_encoder.cpp
        ${CMAKE_SOURCE_DIR}/applications/host_gui/mp3_encoder.cpp)
    target_link_libraries(sushidsp_tests PRIVATE mp3lame)
    add_custom_command(TARGET sushidsp_tests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:mp3lame>" "$<TARGET_FILE_DIR:sushidsp_tests>"
        COMMENT "Copying the LAME library next to sushidsp_tests")
endif()

sushidsp_apply_optimization_flags(sushidsp_tests)
sushidsp_apply_sanitizers(sushidsp_tests)

# Each regression case names its golden folder; the folder sits beside the unit's tests.
set_source_files_properties(nodes/dt3/test_dt3_delay/test_output.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_GOLDEN_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/dt3/goldens/dt3_delay\"")
set_source_files_properties(nodes/hv4/test_hv4/test_output.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_GOLDEN_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/hv4/goldens/hv4\"")
set_source_files_properties(nodes/jmc80/test_jmc80/test_output.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_GOLDEN_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/jmc80/goldens/jmc80\"")
set_source_files_properties(nodes/mark2k/test_mark2k/test_output.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_GOLDEN_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/mark2k/goldens/mark2k\"")
set_source_files_properties(nodes/jmc90/test_jmc90/test_output.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_GOLDEN_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/jmc90/goldens/jmc90\"")
set_source_files_properties(nodes/mark5k/test_mark5k/test_output.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_GOLDEN_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/mark5k/goldens/mark5k\"")
set_source_files_properties(nodes/rektifier/test_rektifier/test_output.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_GOLDEN_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/rektifier/goldens/rektifier\"")
set_source_files_properties(nodes/triple_krown/test_triple_krown/test_output.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_GOLDEN_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/triple_krown/goldens/triple_krown\"")
set_source_files_properties(nodes/amp5051/test_amp5051/test_output.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_GOLDEN_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/amp5051/goldens/amp5051\"")
set_source_files_properties(nodes/tubedreamer/test_tube_dreamer/test_output.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_GOLDEN_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/tubedreamer/goldens/tube_dreamer\"")

# Each test that reads a fixture names the folder of its owner's fixtures.
set_source_files_properties(nodes/room/test_built_room_loss/test_bras_reference.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/room/fixtures/built_room_loss\"")
set_source_files_properties(nodes/room/test_built_room_loss/test_motus_reference.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/room/fixtures/built_room_loss\"")
set_source_files_properties(applications/host_gui/test_rig_controller/test_room.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/room/fixtures/hrtf_set_loader\"")
set_source_files_properties(nodes/room/test_hrtf_set_loader.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/room/fixtures/hrtf_set_loader\"")
set_source_files_properties(nodes/room/test_room_node/test_ears.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/room/fixtures/hrtf_set_loader\"")
set_source_files_properties(nodes/room/test_room_node/test_logging.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/nodes/room/fixtures/hrtf_set_loader\"")
set_source_files_properties(foundation/spice_reference/test_spice_csv.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/foundation/spice_reference/fixtures/spice_csv\"")
set_source_files_properties(session/gear_runtime/test_program_runtime/test_baked_example.cpp
    session/gear_runtime/benchmark_wasm_program.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUSHIDSP_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/session/gear_runtime/fixtures/rack_preamp\"")

# The repository assets folder, for the tests that read a shipped asset.
target_compile_definitions(sushidsp_tests PRIVATE SUSHIDSP_ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets")

# Suite.Case names of the intermittent tests, each with its backlog
# entry. A quarantined test keeps its size and gains the quarantined
# label, which leaves it out of every gating run.
set(SUSHIDSP_QUARANTINED_TESTS "")

# A test's size is its GoogleTest suite-name prefix: Small_*, Medium_* and Large_*, each
# registered with its own label and timeout, in shards per program and size. main.cpp refuses a
# suite with no prefix, so no test of the binary runs until it is named.
# cmake/SushiDSPTests.cmake holds the registration.
sushidsp_register_sized_tests(sushidsp_tests "${SUSHIDSP_QUARANTINED_TESTS}")

# Precompile standard headers plus <gtest/gtest.h> once for sushidsp_tests after shard counting
# has read the source list. Compile-check units and units carrying per-source COMPILE_DEFINITIONS
# skip the shared PCH so header self-sufficiency checks stay honest and Clang sees matching flags.
get_target_property(_sd_test_sources sushidsp_tests SOURCES)
set(_sd_test_pch_skip "")
foreach(_sd_src IN LISTS _sd_test_sources)
    get_source_file_property(_sd_src_defs "${_sd_src}" COMPILE_DEFINITIONS)
    if(_sd_src MATCHES "(^|/)compile_[^/]+\\.cpp$" OR _sd_src_defs)
        list(APPEND _sd_test_pch_skip "${_sd_src}")
    endif()
endforeach()
sushi_precompile_headers(sushidsp_tests
    EXTRA <gtest/gtest.h>
    SKIP ${_sd_test_pch_skip}
)
# The benchmark program: one executable built from every unit's benchmark_<name>.cpp, run by
# `sd bench` and never by `sd test`. Each file registers its own cases; benchmark_main.cpp
# runs them.
add_executable(sushidsp_bench
    benchmark_main.cpp
    foundation/circuits/stages/benchmark_triode_stage.cpp
    foundation/circuits/networks/benchmark_linear_network.cpp
    foundation/circuits/stages/benchmark_plate_feedback_triode_stage.cpp
    foundation/circuits/stages/benchmark_tabulated_transfer.cpp
    foundation/circuits/stages/benchmark_biased_triode_stage.cpp
    foundation/deconvolution/benchmark_deconvolver.cpp
    foundation/math/benchmark_oversampler.cpp
    foundation/math/benchmark_partitioned_convolution.cpp
    foundation/math/benchmark_resampler.cpp
    foundation/math/dk/benchmark_dk_circuit.cpp
    nodes/capture/benchmark_track_player.cpp
    nodes/dt3/benchmark_dt3_delay.cpp
    nodes/hv4/benchmark_hv4.cpp
    nodes/jmc80/benchmark_jmc80.cpp
    nodes/mark2k/benchmark_mark2k.cpp
    nodes/amp5051/benchmark_amp5051.cpp
    nodes/jmc90/benchmark_jmc90.cpp
    nodes/mark5k/benchmark_mark5k.cpp
    nodes/rektifier/benchmark_rektifier.cpp
    nodes/triple_krown/benchmark_triple_krown.cpp
    nodes/pitch_shifter/benchmark_pitch_shifter.cpp
    nodes/room/benchmark_band_response_fit.cpp
    nodes/room/benchmark_binaural_decoder.cpp
    nodes/room/benchmark_early_reflection_renderer.cpp
    nodes/room/benchmark_image_source_solver.cpp
    nodes/room/benchmark_modal_bank.cpp
    nodes/room/benchmark_room_node.cpp
    nodes/room/benchmark_room_render_set.cpp
    nodes/tubedreamer/benchmark_tube_dreamer.cpp
    nodes/tubedreamer/benchmark_tube_dreamer_circuits.cpp
    session/gear_runtime/benchmark_wasm_program.cpp
)
target_link_libraries(sushidsp_bench PRIVATE
    SushiDSP::sushi_dsp_benchmark_harness
    SushiDSP::sushi_dsp
    SushiDSP::tubedreamer
    SushiDSP::jmc80
    SushiDSP::mark2k
    SushiDSP::amp5051
    SushiDSP::hv4
    SushiDSP::jmc90
    SushiDSP::mark5k
    SushiDSP::rektifier
    SushiDSP::triple_krown
    SushiDSP::pitch_shifter
    SushiDSP::capture
    SushiDSP::dt3
    SushiDSP::room
    SushiDSP::sushi_dsp_circuit_blocks
    SushiDSP::room_scenes
    SushiDSP::gear_runtime
)
target_include_directories(sushidsp_bench PRIVATE
    ${CMAKE_SOURCE_DIR}/modules/session/gear_runtime/programs)
# The host's benchmarks link the objects of the host itself, all but its main().
if(TARGET sushidsp_host_gui)
    find_package(OpenGL REQUIRED)
    target_sources(sushidsp_bench PRIVATE
        applications/host_gui/benchmark_session.cpp
        applications/host_gui/benchmark_switched_off.cpp
        applications/host_gui/benchmark_take_reader.cpp
        applications/host_gui/ui/benchmark_tracks_view.cpp
        "$<FILTER:$<TARGET_OBJECTS:sushidsp_host_gui>,EXCLUDE,/main[.]cpp[.]>")
    target_link_libraries(sushidsp_bench PRIVATE
        "$<TARGET_PROPERTY:sushidsp_host_gui,LINK_LIBRARIES>")
    target_include_directories(sushidsp_bench PRIVATE
        ${CMAKE_SOURCE_DIR}/tests ${CMAKE_SOURCE_DIR}/applications/host_gui)
endif()
# The folder benchmark_harness reads each case's checks file from.
target_compile_definitions(sushidsp_bench PRIVATE SUSHIDSP_TESTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
sushidsp_apply_optimization_flags(sushidsp_bench)
sushidsp_apply_lto(sushidsp_bench)
sushidsp_apply_sanitizers(sushidsp_bench)
sushi_precompile_headers(sushidsp_bench)
