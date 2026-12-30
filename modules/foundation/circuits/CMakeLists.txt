# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushidsp_require_same_tier_edge(circuits core)
sushidsp_require_same_tier_edge(circuits log)
sushidsp_require_same_tier_edge(circuits math)

add_library(sushi_dsp_circuits STATIC
    source/amplifier/amplifier_chain.cpp
    source/amplifier/amplifier_bench.cpp
    source/amplifier/drawn_triode.cpp
    source/amplifier/fitted_parts.cpp
    source/amplifier/gear_bench.cpp
    source/amplifier/master_section.cpp
    source/amplifier/open_loop_power_amplifier.cpp
    source/amplifier/panel_stage_selector.cpp
    source/amplifier/power_amplifier.cpp
    source/amplifier/power_tube_change.cpp
    source/amplifier/program_knobs.cpp
    source/amplifier/program_stage.cpp
    source/fmv_tone_stack.cpp
    source/models/diode_kind.cpp
    source/models/power_tube_kind.cpp
    source/models/triode_kind.cpp
    source/networks/coupled_divider.cpp
    source/networks/gain_control.cpp
    source/networks/loaded_tone_stack.cpp
    source/networks/master_control.cpp
    source/slider_bus_equalizer.cpp
    source/speaker_feedback_loop.cpp
    source/stages/biased_triode_stage.cpp
    source/stages/conducting_grid_transfer.cpp
    source/stages/long_tailed_pair.cpp
    source/stages/long_tailed_pair_circuit.cpp
    source/stages/output_transformer_stage.cpp
    source/stages/pentode_stage.cpp
    source/stages/plate_feedback_triode_stage.cpp
    source/stages/power_supply_sag_stage.cpp
    source/stages/resonance_control.cpp
    source/stages/tabulated_transfer.cpp
    source/stages/triode_operating_point.cpp
    source/stages/triode_stage.cpp
)
add_library(SushiDSP::sushi_dsp_circuits ALIAS sushi_dsp_circuits)
sushidsp_apply_optimization_flags(sushi_dsp_circuits)
sushidsp_apply_lto(sushi_dsp_circuits)
sushidsp_apply_warning_flags(sushi_dsp_circuits)
sushidsp_apply_sanitizers(sushi_dsp_circuits)
sushi_precompile_headers(sushi_dsp_circuits)
target_include_directories(sushi_dsp_circuits PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_include_directories(sushi_dsp_circuits PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/source)
target_link_libraries(sushi_dsp_circuits PUBLIC SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_log
    SushiDSP::sushi_dsp_math)
