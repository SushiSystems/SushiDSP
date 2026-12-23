/**************************************************************************/
/* amp5051.cpp                                                            */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiDSP                                */
/*                https://github.com/SushiSystems/SushiDSP                */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file amp5051.cpp
 * @brief Implements the 5051 lead channel from its grid stopper to its output clamp.
 * @author Mustafa Garip
 */

// _USE_MATH_DEFINES must precede every include: it is what makes MSVC's <cmath> declare M_PI.
#define _USE_MATH_DEFINES

#include <SushiDSP/nodes/amp5051/amp5051.hpp>

#include <SushiDSP/foundation/circuits/output_safety_clamp.hpp>
#include <SushiDSP/foundation/core/node_counters.hpp>
#include <SushiDSP/foundation/profile/profile.hpp>
#include <SushiDSP/foundation/profile/sushidsp_profile_names.hpp>
#include <SushiDSP/foundation/circuits/stages/miller_input_capacitance.hpp>
#include <SushiDSP/foundation/circuits/stages/power_tube_presets.hpp>

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <cstring>
#include <utility>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace SushiDSP
{
    namespace regions = profile::names::amp5051;

    namespace
    {
        /// @brief 5051 lead, two 6L6GC per push-pull side: the RCA 6L6GC sheet's class AB1
        /// point (450 V, 400 V screen, Raa 5600 Ohm, 55 W) doubled, at the dossier's 2 x 30 mA idle
        /// and -55 V bias (modules/nodes/amp5051/README.md, "The power tubes").
        constexpr PowerTubePreset K_AMP5051_POWER6_L6_GC{39000.0f,
                                                            220000.0f,
                                                            -55.0f,
                                                            5.995340f,
                                                            K_PENTODE_EL34_GRID_CONDUCTION,
                                                            PlateSwing{42.0f, 350.4283f}};

        // Each "section" below is in the 5051 dossier; see modules/nodes/amp5051/README.md.

        // The signal order triode_stage_count() and grid_excursion_peak_volts() report in.
        constexpr std::size_t K_TRIODE_STAGE_COUNT = 8;

        // Small-signal gains, dossier section 3's per-stage table at B+ = 340 V.
        constexpr float K_V1A_GAIN = 77.4f;
        constexpr float K_V1B_GAIN = 65.2f;
        constexpr float K_V2A_GAIN = 2.21f; // The cold clipper, R15 39k unbypassed.
        constexpr float K_V2B_GAIN = 77.4f;
        constexpr float K_V5B_GAIN = 41.4f;
        constexpr float K_V5A_GAIN = 25.3f;
        constexpr float K_V3A_GAIN = 14.0f; // R14 3.3k read as unbypassed in the audio band.

        /// @brief The pair's full single-triode gain, mu * Ra / (ra + Ra), on the average of R46
        /// 82k and R58 100k, 91 kOhm, at the solved point below: the Koren 12AX7's Jacobian at
        /// Vgk -1.174528 V, Vpk 188.386 V gives gm 2.12024 mA/V and ra 44.655 kOhm, so mu is
        /// 94.6792 and the gain 94.6792 * 91 / (44.655 + 91) = 63.512682. The pair's
        /// single-ended split is K_PHASE_INVERTER_DEGENERATION below, so this figure is not halved.
        constexpr float K_PHASE_INVERTER_GAIN = 63.512682f;

        // Grid-leak resistors, dossier section 2's diagram, one per driven grid.
        constexpr float K_V1A_GRID_LEAK = 1000000.0f; // R25 at the input jack.
        constexpr float K_V1B_GRID_LEAK = 803000.0f; // R82 470k in series with the pot node's 333k.
        constexpr float K_V2A_GRID_LEAK = 1000000.0f;            // R9.
        constexpr float K_V2B_GRID_LEAK = 330000.0f;             // R11 at V2A's output node.
        constexpr float K_V5B_GRID_LEAK = 100000.0f;             // R101.
        constexpr float K_V5A_GRID_LEAK = 1000000.0f;            // R91.
        constexpr float K_V3A_GRID_LEAK = 1000000.0f;            // R26.
        constexpr float K_PHASE_INVERTER_GRID_LEAK = 1000000.0f; // R50, node X to V4B's grid.

        // Cathode bias: dossier section 3's DC table at B+ = 340 V, the middle of three columns.
        constexpr float K_V1A_CATHODE_BIAS = -0.90f;
        constexpr float K_V1B_CATHODE_BIAS = -1.34f;
        constexpr float K_V2A_CATHODE_BIAS = -4.00f;
        constexpr float K_V2B_CATHODE_BIAS = -0.90f;
        constexpr float K_V5B_CATHODE_BIAS = -1.49f;
        constexpr float K_V5A_CATHODE_BIAS = -2.00f;
        constexpr float K_V3A_CATHODE_BIAS = -2.53f;

        /// @brief The pair's grid-cathode bias, solved rather than chosen: section 5 returns both
        /// grid leaks (R50, R53) to node X below R52 470 Ohm, so Vgk = -2 * Ia * 470 with the
        /// pair's 2 * Ia through the 15.17 kOhm tail. The Koren 12AX7 on the 91 kOhm average
        /// plate at B+ 340 V settles at Ia 1.249497 mA, Vk 37.910 V and Vgk -1.174528 V.
        constexpr float K_PHASE_INVERTER_CATHODE_BIAS = -1.174528f;

        // Plate swings, one per triode, are solved on the 340 V load line with Vk held at idle.

        /// @brief V1A's plate swing: 340 - 145.998 up, 145.998 - 73.699 down.
        constexpr PlateSwing K_V1A_PLATE_SWING{194.002f, 72.300f};

        /// @brief V1B's plate swing: 340 - 208.452 up, 208.452 - 114.776 down.
        constexpr PlateSwing K_V1B_PLATE_SWING{131.548f, 93.677f};

        /// @brief V2A's plate swing: 340 - 329.750 up, 329.750 - 116.728 down. The cold clipper
        /// sits 10 V below the rail, so it clips its positive half-cycle almost at once.
        constexpr PlateSwing K_V2A_PLATE_SWING{10.250f, 213.022f};

        /// @brief V2B's plate swing: 340 - 145.998 up, 145.998 - 73.699 down.
        constexpr PlateSwing K_V2B_PLATE_SWING{194.002f, 72.300f};

        /// @brief V5B's plate swing: 340 - 190.670 up, 190.670 - 74.195 down.
        constexpr PlateSwing K_V5B_PLATE_SWING{149.330f, 116.474f};

        /// @brief V5A's plate swing: 340 - 249.258 up, 249.258 - 115.257 down.
        constexpr PlateSwing K_V5A_PLATE_SWING{90.742f, 134.001f};

        /// @brief V3A's plate swing: 340 - 287.955 up, 287.955 - 139.854 down.
        constexpr PlateSwing K_V3A_PLATE_SWING{52.045f, 148.101f};

        /// @brief The voltage at the send follower's cathode that a full-scale sample stands for
        /// in the effects loop; pinned by the loop's calibration test.
        constexpr float K_LOOP_FULL_SCALE_VOLTS = 100.0f;

        /// @brief The pair's plate swing on the 91 kOhm average plate at the solved point above:
        /// 340 - 226.296 up, 226.296 - 146.699 down, the bottom solved at Vgk = 0 with the
        /// cathode held at its 37.910 V idle voltage.
        constexpr PlateSwing K_PHASE_INVERTER_PLATE_SWING{113.704f, 79.597f};

        // Source resistances: the Thevenin impedance each grid is driven from.
        constexpr float K_V1A_SOURCE_RESISTANCE = 90000.0f; // R27 22k plus R22 68k.
        constexpr float K_V1B_SOURCE_RESISTANCE =
            671500.0f; // (40.3k + R29 470k) || 333k, plus R82 470k.
        constexpr float K_V2A_SOURCE_RESISTANCE = 333700.0f; // (30.7k + R6 470k) || R9 1M.
        constexpr float K_V2B_SOURCE_RESISTANCE = 281100.0f; // (75.0k || R11 330k) plus R7 220k.
        constexpr float K_V5B_SOURCE_RESISTANCE = 91200.0f;  // (40.3k + R32 1M) || R101 100k.
        constexpr float K_V5A_SOURCE_RESISTANCE = 671730.0f; // (46.3k + R87 1M + R88 1M) || R91 1M.
        constexpr float K_V3A_SOURCE_RESISTANCE = 200000.0f; // The post-gain node's R85 || R81.
        constexpr float K_PHASE_INVERTER_SOURCE_RESISTANCE = 132800.0f; // 32.8k plus R48 100k.

        // Interstage dividers, dossier section 3: the series element against the shunt at the grid.
        constexpr float K_V1B_TO_V2A_ATTENUATION = 0.680f;  // R9 1M / (R6 470k + R9 1M), -3.34 dB.
        constexpr float K_V2A_TO_V2B_ATTENUATION = 0.8147f; // R11 330k against V2A's 75.0k source.
        constexpr float K_V2B_TO_V5B_ATTENUATION =
            0.0909f; // R101 100k / (R32 1M + R101 100k), -20.8 dB.

        // The three 1 MOhm resistors give R91 / (R87 + R88 + R91) = 0.3333.
        constexpr float K_V5B_TO_V5A_ATTENUATION = 0.3333f;

        /// @brief The pair's tail degeneration, a divide at the inverter's input.
        /// @see modules/nodes/amp5051/README.md, "The pair's operating point"
        constexpr float K_PHASE_INVERTER_DEGENERATION = 1.914527f;

        // Dossier section 5: 220 kOhm leak, 35.3 kOhm plate impedance, 220/(220 + 35.3) = 0.8617.
        constexpr float K_PHASE_INVERTER_TO_POWER_TUBE_ATTENUATION = 0.8617f;

        /// @brief The level the output transformer stage receives at the pair's full clip: the
        /// 2 x 20.833 V x 0.05 this chain delivered before PentodeStage became volt-true. The
        /// unit the transformer stage works in is a corpus convention, held across every
        /// amplifier so one transformer model serves them all.
        constexpr float K_TRANSFORMER_FULL_CLIP_UNITS = 2.083333f;

        /// @brief The output trim from the 6L6GC plates to the transformer's units: the pair's
        /// full swing, K_AMP5051_POWER6_L6_GC's two headrooms summed, lands at
        /// K_TRANSFORMER_FULL_CLIP_UNITS.
        constexpr float K_POWER_TUBE_TO_TRANSFORMER_ATTENUATION =
            K_TRANSFORMER_FULL_CLIP_UNITS /
            (K_AMP5051_POWER6_L6_GC.plate_swing.headroom_to_supply_volts +
             K_AMP5051_POWER6_L6_GC.plate_swing.headroom_to_bottom_volts);

        // Dossier section 3: the follower is the scalar 0.98 and its coupling capacitor.
        constexpr float K_CATHODE_FOLLOWER_GAIN = 0.98f;

        /// @brief Grid bias mismatch between the two halves of the output stage, an input-referred
        /// offset in real volts: the corpus's 0.03 model volts through the deleted 0.0631313 grid
        /// scale (modules/nodes/amp5051/README.md, "The power tubes"). Not a dossier value.
        constexpr float K_POWER_TUBE_GRID_BIAS_MISMATCH_VOLTS = 0.475200f;

        // Not dossier values: all five below are the corpus's stand-in figures.
        constexpr float K_OUTPUT_TRANSFORMER_ROLLOFF_HZ = 60.0f;
        constexpr float K_OUTPUT_TRANSFORMER_LEAKAGE_HZ = 8000.0f;
        constexpr float K_OUTPUT_TRANSFORMER_SATURATION_DRIVE = 0.3f;
        constexpr float K_SAG_AMOUNT = 0.3f;
        constexpr float K_SAG_RECOVERY_TIME_SECONDS = 0.05f;

        // Every Miller pole below is driven from the previous stage's plate load alone.

        // Plate loads, dossier section 2, one per driving stage.
        constexpr double K_V1A_PLATE_LOAD_OHMS = 220000.0; // R2.
        constexpr double K_V1B_PLATE_LOAD_OHMS = 100000.0; // R3.
        constexpr double K_V2A_PLATE_LOAD_OHMS = 100000.0; // R1.
        constexpr double K_V2B_PLATE_LOAD_OHMS = 220000.0; // R4.
        constexpr double K_V5B_PLATE_LOAD_OHMS = 220000.0; // R96.
        constexpr double K_V5A_PLATE_LOAD_OHMS = 100000.0; // R86.
        constexpr double K_V3A_PLATE_LOAD_OHMS = 68000.0;  // R5.

        // Input network, dossier section 2: R22 68 kOhm, C20 39 pF, 1/(2*pi*68k*39p) = 60.01 kHz.
        constexpr double K_INPUT_STOPPER_OHMS = 68000.0;
        constexpr double K_INPUT_SHUNT_FARADS = 39e-12;

        // Coupling capacitors and their loads, dossier section 2; each pair's corner follows it.
        constexpr double K_C6_FARADS = 22e-9, kC6LoadOhms = 470000.0;    // R29:         15.39 Hz.
        constexpr double K_C2_FARADS = 22e-9, kC2LoadOhms = 1470000.0;   // R6 + R9:      4.92 Hz.
        constexpr double K_C1_FARADS = 22e-9, kC1LoadOhms = 405000.0;    // 75.0k + R11: 17.86 Hz.
        constexpr double K_C57_FARADS = 22e-9, kC57LoadOhms = 1100000.0; // R32 + R101:   6.58 Hz.
        constexpr double K_C56_FARADS = 22e-9, kC56LoadOhms = 3000000.0; // R87+R88+R91:  2.41 Hz.
        constexpr double K_C11_FARADS = 47e-9, kC11LoadOhms = 1000000.0; // R26:          3.39 Hz,
        // the dossier's own 3.4 Hz.

        // C52 into V3B's bootstrapped grid, near 50 MOhm (dossier section 3), gives 0.145 Hz.
        constexpr double K_C52_FARADS = 22e-9, kC52LoadOhms = 50000000.0;

        // C49 works into R48 100 kOhm and R50 1 MOhm in series: 1/(2*pi*22n*1.1M) = 6.58 Hz.
        constexpr double K_C49_FARADS = 22e-9, kC49LoadOhms = 1100000.0;

        // The lead pre-gain treble peaker, dossier section 3: zero 153.92 Hz, pole 371.17 Hz.
        constexpr double K_PRE_GAIN_PEAKER_ZERO_HZ = 153.92;
        constexpr double K_PRE_GAIN_PEAKER_POLE_HZ = 371.17;
        constexpr float K_PRE_GAIN_PEAKER_LOW_GAIN = 0.41469f;

        // C48 1 nF at V2A's output node, dossier section 3: 1/(2*pi*1n*(75.0k || 330k)) = 2603 Hz.
        constexpr double K_C48_CORNER_HZ = 2603.1;

        // The bypassed cathodes are first-order shelves; V1A, V2B: zero 156.03 Hz, pole 212.60 Hz.
        constexpr double K_V1A_CATHODE_ZERO_HZ = 156.03, kV1aCathodePoleHz = 212.60;
        constexpr float K_V1A_CATHODE_LOW_GAIN = 0.73391f;

        // V1B: 100k/1.02k at ra 44.4k, mu 94.1 gives zero 156.03 Hz, pole 260.90 Hz, depth 0.5980.
        constexpr double K_V1B_CATHODE_ZERO_HZ = 156.03, kV1bCathodePoleHz = 260.90;
        constexpr float K_V1B_CATHODE_LOW_GAIN = 0.59805f;

        // V3A's C61 4.7 nF: zero 10.261 kHz, pole 32.777 kHz, unity below the zero.
        constexpr double K_V3A_CATHODE_ZERO_HZ = 10261.0, kV3aCathodePoleHz = 32777.0;
        constexpr float K_V3A_CATHODE_LOW_GAIN = 1.0f;

        // Dossier section 6 gives +10 dB for both Presence and Resonance; the +10 dB is the loop's.
        constexpr float K_MAX_PRESENCE_DB = 10.0f;
        constexpr float K_RESONANCE_MAX_BOOST_DB = 10.0f;

        // Each corner sits on the plateau side of its frequency; 600 Hz reads 9.90 dB at 2 kHz.
        constexpr float K_PRESENCE_HZ = 600.0f;

        // The cabinet resonant frequency is taken as 100 Hz, where a 330 Hz corner reads 9.90 dB.
        constexpr float K_RESONANCE_CORNER_HZ = 330.0f;

        constexpr double K_FILTER_Q = 0.7071;
        constexpr float K_SMOOTHING_MS = 20.0f;

        // Below this change in a knob the coefficient rebuild is skipped.
        constexpr float K_COEFFICIENT_EPSILON = 1e-4f;

        constexpr float K_MIN_POST_GAIN_DB = -60.0f;
        constexpr float K_MAX_POST_GAIN_DB = 12.0f;
        constexpr float K_MIN_INPUT_TRIM_DB = -24.0f;
        constexpr float K_MAX_INPUT_TRIM_DB = 24.0f;
        constexpr float K_MIN_OUTPUT_DB = -60.0f;
        constexpr float K_MAX_OUTPUT_DB = 12.0f;

        /// @brief Returns the corner of a first-order RC network.
        /// @param resistance_ohms The resistance the capacitor works into.
        /// @param capacitance_farads The capacitance.
        /// @return The -3 dB corner in hertz.
        double corner_hz(double resistance_ohms, double capacitance_farads)
        {
            return 1.0 / (2.0 * M_PI * resistance_ohms * capacitance_farads);
        }

        /// @brief Returns the corner of one grid's Miller input-capacitance pole.
        /// @param stage_voltage_gain The driven stage's mid-band gain, which multiplies Cgp.
        /// @param plate_load_ohms The driving stage's plate load.
        /// @return The -3 dB corner of the grid's RC pole, in hertz.
        double miller_corner_hz(double stage_voltage_gain, double plate_load_ohms)
        {
            return K_TRIODE12_AX7_MILLER_CAPACITANCE.corner_hz(stage_voltage_gain, plate_load_ohms);
        }

        /// @brief The presence shelf's boost at a knob position.
        /// @param normalized Pot position in [0, 1]; 0.5 is flat.
        /// @return The shelf gain in decibels.
        float presence_gain_db(float normalized)
        {
            return (normalized - 0.5f) * 2.0f * K_MAX_PRESENCE_DB;
        }

        /// @brief The fraction of its travel an audio-taper pot passes at the middle of its
        /// rotation, the datasheet figure for a 10 % "A" taper
        /// (the grid knee antialiasing design spec in the version history section 6).
        constexpr float K_PRE_GAIN_TAPER_MIDPOINT_FRACTION = 0.10f;

        /// @brief The base of the exponential taper, ((1 - m) / m)^2, which puts the law exactly
        /// at m for half rotation: 81 for m = 0.10.
        constexpr float K_PRE_GAIN_TAPER_BASE =
            (1.0f - K_PRE_GAIN_TAPER_MIDPOINT_FRACTION) *
            (1.0f - K_PRE_GAIN_TAPER_MIDPOINT_FRACTION) /
            (K_PRE_GAIN_TAPER_MIDPOINT_FRACTION * K_PRE_GAIN_TAPER_MIDPOINT_FRACTION);

        /// @brief VR2's division ratio: an exponential audio taper (b^n - 1) / (b - 1), 0 at the
        /// bottom of the travel, 0.10 at noon and 1 wide open, where the whole pot node reaches
        /// V1B's grid.
        /// @param normalized Pot position in [0, 1].
        /// @return The fraction of the pot node the wiper passes.
        float pre_gain_attenuation(float normalized)
        {
            return (std::pow(K_PRE_GAIN_TAPER_BASE, normalized) - 1.0f) /
                   (K_PRE_GAIN_TAPER_BASE - 1.0f);
        }
    } // namespace

    Amp5051::Amp5051()
        : v1a_(K_V1A_SOURCE_RESISTANCE, K_V1A_GRID_LEAK, K_V1A_CATHODE_BIAS, K_V1A_GAIN,
               K_TRIODE12_AX7_GRID_CONDUCTION, K_V1A_PLATE_SWING),
          v1b_(K_V1B_SOURCE_RESISTANCE, K_V1B_GRID_LEAK, K_V1B_CATHODE_BIAS, K_V1B_GAIN,
               K_TRIODE12_AX7_GRID_CONDUCTION, K_V1B_PLATE_SWING),
          v2a_(K_V2A_SOURCE_RESISTANCE, K_V2A_GRID_LEAK, K_V2A_CATHODE_BIAS, K_V2A_GAIN,
               K_TRIODE12_AX7_GRID_CONDUCTION, K_V2A_PLATE_SWING),
          v2b_(K_V2B_SOURCE_RESISTANCE, K_V2B_GRID_LEAK, K_V2B_CATHODE_BIAS, K_V2B_GAIN,
               K_TRIODE12_AX7_GRID_CONDUCTION, K_V2B_PLATE_SWING),
          v5b_(K_V5B_SOURCE_RESISTANCE, K_V5B_GRID_LEAK, K_V5B_CATHODE_BIAS, K_V5B_GAIN,
               K_TRIODE12_AX7_GRID_CONDUCTION, K_V5B_PLATE_SWING),
          v5a_(K_V5A_SOURCE_RESISTANCE, K_V5A_GRID_LEAK, K_V5A_CATHODE_BIAS, K_V5A_GAIN,
               K_TRIODE12_AX7_GRID_CONDUCTION, K_V5A_PLATE_SWING),
          tone_stack_(48000.0 * K_OVERSAMPLING_FACTOR),
          v3a_(K_V3A_SOURCE_RESISTANCE, K_V3A_GRID_LEAK, K_V3A_CATHODE_BIAS, K_V3A_GAIN,
               K_TRIODE12_AX7_GRID_CONDUCTION, K_V3A_PLATE_SWING),
          phase_inverter_(K_PHASE_INVERTER_SOURCE_RESISTANCE, K_PHASE_INVERTER_GRID_LEAK,
                          K_PHASE_INVERTER_CATHODE_BIAS, K_PHASE_INVERTER_GAIN,
                          K_TRIODE12_AX7_GRID_CONDUCTION, K_PHASE_INVERTER_PLATE_SWING),
          power_tube_a_(K_AMP5051_POWER6_L6_GC), power_tube_b_(K_AMP5051_POWER6_L6_GC),
          output_transformer_(48000.0 * K_OVERSAMPLING_FACTOR, K_OUTPUT_TRANSFORMER_ROLLOFF_HZ,
                              K_OUTPUT_TRANSFORMER_LEAKAGE_HZ,
                              K_OUTPUT_TRANSFORMER_SATURATION_DRIVE),
          sag_(48000.0 * K_OVERSAMPLING_FACTOR, K_SAG_AMOUNT, K_SAG_RECOVERY_TIME_SECONDS),
          resonance_shelf_(48000.0, K_RESONANCE_CORNER_HZ, K_RESONANCE_MAX_BOOST_DB)
    {
        power_tube_grid_bias_mismatch_volts_ = K_POWER_TUBE_GRID_BIAS_MISMATCH_VOLTS;
        resonance_shelf_.set_depth(resonance_.target());
    }

    void Amp5051::prepare(const PrepareInfo& info)
    {
        sample_rate_ = info.sample_rate;

        // Every filter from the grid stopper to the sag stage is derived at the oversampled rate.
        const double rate = sample_rate_ * K_OVERSAMPLING_FACTOR;

        input_low_pass_.set_one_pole_low_pass(
            rate, corner_hz(K_INPUT_STOPPER_OHMS, K_INPUT_SHUNT_FARADS));
        c6_coupling_.set_first_order_high_pass(rate, corner_hz(kC6LoadOhms, K_C6_FARADS));
        pre_gain_peaker_.set_first_order_shelf(
            rate, K_PRE_GAIN_PEAKER_ZERO_HZ, K_PRE_GAIN_PEAKER_POLE_HZ, K_PRE_GAIN_PEAKER_LOW_GAIN);
        c2_coupling_.set_first_order_high_pass(rate, corner_hz(kC2LoadOhms, K_C2_FARADS));
        c1_coupling_.set_first_order_high_pass(rate, corner_hz(kC1LoadOhms, K_C1_FARADS));
        c48_low_pass_.set_one_pole_low_pass(rate, K_C48_CORNER_HZ);
        c57_coupling_.set_first_order_high_pass(rate, corner_hz(kC57LoadOhms, K_C57_FARADS));
        c56_coupling_.set_first_order_high_pass(rate, corner_hz(kC56LoadOhms, K_C56_FARADS));
        c52_coupling_.set_first_order_high_pass(rate, corner_hz(kC52LoadOhms, K_C52_FARADS));
        c11_coupling_.set_first_order_high_pass(rate, corner_hz(kC11LoadOhms, K_C11_FARADS));
        c49_coupling_.set_first_order_high_pass(rate, corner_hz(kC49LoadOhms, K_C49_FARADS));

        v1a_cathode_shelf_.set_first_order_shelf(rate, K_V1A_CATHODE_ZERO_HZ, kV1aCathodePoleHz,
                                                 K_V1A_CATHODE_LOW_GAIN);
        v1b_cathode_shelf_.set_first_order_shelf(rate, K_V1B_CATHODE_ZERO_HZ, kV1bCathodePoleHz,
                                                 K_V1B_CATHODE_LOW_GAIN);
        v2b_cathode_shelf_.set_first_order_shelf(rate, K_V1A_CATHODE_ZERO_HZ, kV1aCathodePoleHz,
                                                 K_V1A_CATHODE_LOW_GAIN);
        v3a_cathode_shelf_.set_first_order_shelf(rate, K_V3A_CATHODE_ZERO_HZ, kV3aCathodePoleHz,
                                                 K_V3A_CATHODE_LOW_GAIN);

        v1b_grid_miller_.set_one_pole_low_pass(rate,
                                               miller_corner_hz(K_V1B_GAIN, K_V1A_PLATE_LOAD_OHMS));
        v2a_grid_miller_.set_one_pole_low_pass(rate,
                                               miller_corner_hz(K_V2A_GAIN, K_V1B_PLATE_LOAD_OHMS));
        v2b_grid_miller_.set_one_pole_low_pass(rate,
                                               miller_corner_hz(K_V2B_GAIN, K_V2A_PLATE_LOAD_OHMS));
        v5b_grid_miller_.set_one_pole_low_pass(rate,
                                               miller_corner_hz(K_V5B_GAIN, K_V2B_PLATE_LOAD_OHMS));
        v5a_grid_miller_.set_one_pole_low_pass(rate,
                                               miller_corner_hz(K_V5A_GAIN, K_V5B_PLATE_LOAD_OHMS));
        v3a_grid_miller_.set_one_pole_low_pass(rate,
                                               miller_corner_hz(K_V3A_GAIN, K_V5A_PLATE_LOAD_OHMS));
        phase_inverter_grid_miller_.set_one_pole_low_pass(
            rate, miller_corner_hz(K_PHASE_INVERTER_GAIN, K_V3A_PLATE_LOAD_OHMS));

        tone_stack_ = Amp5051ToneStack(rate);
        output_transformer_ = OutputTransformerStage(rate, K_OUTPUT_TRANSFORMER_ROLLOFF_HZ,
                                                     K_OUTPUT_TRANSFORMER_LEAKAGE_HZ,
                                                     K_OUTPUT_TRANSFORMER_SATURATION_DRIVE);
        sag_ = PowerSupplySagStage(rate, K_SAG_AMOUNT, K_SAG_RECOVERY_TIME_SECONDS);

        // Presence and resonance sit after the decimator, so they are derived at the base rate.
        presence_shelf_.set_high_shelf(sample_rate_, K_PRESENCE_HZ,
                                       presence_gain_db(presence_.target()), K_FILTER_Q);
        resonance_shelf_ =
            ResonanceControl(sample_rate_, K_RESONANCE_CORNER_HZ, K_RESONANCE_MAX_BOOST_DB);
        resonance_shelf_.set_depth(resonance_.target());

        SmoothedParameter* const smoothed[] = {
            &pre_gain_, &resonance_, &presence_,        &low_,        &mid_,
            &high_,     &post_gain_, &input_trim_gain_, &output_gain_};
        for (SmoothedParameter* parameter : smoothed)
        {
            parameter->prepare(sample_rate_, K_SMOOTHING_MS);
            parameter->snap(parameter->target());
        }
        applied_low_ = -1.0f;
        applied_mid_ = -1.0f;
        applied_high_ = -1.0f;
        applied_presence_ = -1.0f;
        applied_resonance_ = -1.0f;

        oversampler_ = std::make_unique<Oversampler8x>(info.max_block);
        scratch_base_.assign(info.max_block, 0.0f);
        scratch_oversampled_.assign(
            static_cast<std::size_t>(info.max_block) * K_OVERSAMPLING_FACTOR, 0.0f);

        reset();
    }

    void Amp5051::set_section(AmplifierSection section)
    {
        section_ = section;
    }

    AmplifierSection Amp5051::section() const
    {
        return section_;
    }

    float Amp5051::render_preamp(float input, float pre_gain_scalar, float post_gain)
    {
        const float v1a_out = v1a_cathode_shelf_.process_sample(
            v1a_.process_sample(input_low_pass_.process_sample(input)));

        const float v1b_in = v1b_grid_miller_.process_sample(
            pre_gain_peaker_.process_sample(c6_coupling_.process_sample(v1a_out)) *
            pre_gain_scalar);
        const float v1b_out =
            v1b_cathode_shelf_.process_sample(v1b_.process_sample(v1b_in));

        const float v2a_in = v2a_grid_miller_.process_sample(
            c2_coupling_.process_sample(v1b_out) * K_V1B_TO_V2A_ATTENUATION);
        const float v2a_out = v2a_.process_sample(v2a_in);

        const float v2b_in = v2b_grid_miller_.process_sample(
            c48_low_pass_.process_sample(c1_coupling_.process_sample(v2a_out)) *
            K_V2A_TO_V2B_ATTENUATION);
        const float v2b_out =
            v2b_cathode_shelf_.process_sample(v2b_.process_sample(v2b_in));

        const float v5b_in = v5b_grid_miller_.process_sample(
            c57_coupling_.process_sample(v2b_out) * K_V2B_TO_V5B_ATTENUATION);
        const float v5b_out = v5b_.process_sample(v5b_in);

        const float v5a_in = v5a_grid_miller_.process_sample(
            c56_coupling_.process_sample(v5b_out) * K_V5B_TO_V5A_ATTENUATION);
        const float v5a_out = v5a_.process_sample(v5a_in);

        // The tone stack carries R24's loss and the C59/R94 leg, so no divider precedes it.
        const float post_gain_node = tone_stack_.process_sample(v5a_out) * post_gain;

        // V3B is a scalar and its coupling capacitor (amp5051/README.md).
        return c52_coupling_.process_sample(post_gain_node) * K_CATHODE_FOLLOWER_GAIN;
    }

    float Amp5051::render_power_amp(float loop_return)
    {
        const float v3a_in =
            v3a_grid_miller_.process_sample(c11_coupling_.process_sample(loop_return));
        const float v3a_out =
            v3a_cathode_shelf_.process_sample(v3a_.process_sample(v3a_in));

        const float pair_in = phase_inverter_grid_miller_.process_sample(
            c49_coupling_.process_sample(v3a_out) / K_PHASE_INVERTER_DEGENERATION);
        const float pair_out = phase_inverter_.process_sample(pair_in) *
                               K_PHASE_INVERTER_TO_POWER_TUBE_ATTENUATION;

        const float power_a = power_tube_a_.process_sample(pair_out);
        const float power_b =
            power_tube_b_.process_sample(-pair_out - power_tube_grid_bias_mismatch_volts_);
        const float power_out =
            (power_a - power_b) * K_POWER_TUBE_TO_TRANSFORMER_ATTENUATION;

        // The transformer and the sag stage are nonlinear, so both stay in the 8x region.
        return sag_.process_sample(output_transformer_.process_sample(power_out));
    }

    void Amp5051::process(ProcessContext& context)
    {
        const float* input = context.inputs[0];
        float* output = context.outputs[0];
        const std::uint32_t frames = context.frames;
        const std::uint32_t oversampled_frames = frames * K_OVERSAMPLING_FACTOR;

        // Control changes are only ever targets here; see modules/nodes/amp5051/README.md.
        const float pre_gain = pre_gain_.skip(frames);
        const float low = low_.skip(frames);
        const float mid = mid_.skip(frames);
        const float high = high_.skip(frames);
        const float resonance = resonance_.skip(frames);
        const float presence = presence_.skip(frames);
        const float input_gain = input_trim_gain_.skip(frames);
        const float post_gain = post_gain_.skip(frames);
        const float output_gain = output_gain_.skip(frames);

        if (std::fabs(low - applied_low_) > K_COEFFICIENT_EPSILON)
        {
            tone_stack_.set_low(low);
            applied_low_ = low;
        }
        if (std::fabs(mid - applied_mid_) > K_COEFFICIENT_EPSILON)
        {
            tone_stack_.set_mid(mid);
            applied_mid_ = mid;
        }
        if (std::fabs(high - applied_high_) > K_COEFFICIENT_EPSILON)
        {
            tone_stack_.set_high(high);
            applied_high_ = high;
        }
        if (std::fabs(presence - applied_presence_) > K_COEFFICIENT_EPSILON)
        {
            presence_shelf_.set_high_shelf(sample_rate_, K_PRESENCE_HZ, presence_gain_db(presence),
                                           K_FILTER_Q);
            applied_presence_ = presence;
        }
        if (std::fabs(resonance - applied_resonance_) > K_COEFFICIENT_EPSILON)
        {
            resonance_shelf_.set_depth(resonance);
            applied_resonance_ = resonance;
        }

        const float pre_gain_scalar = pre_gain_attenuation(pre_gain);
        const bool runs_preamp = section_ != AmplifierSection::PowerAmp;
        const bool runs_power_amp = section_ != AmplifierSection::Preamp;

        {
            SD_ZONE_GROUP(regions::K_INPUT_ZONE, regions::K_GROUP);
            for (std::uint32_t i = 0; i < frames; ++i)
            {
                scratch_base_[i] =
                    input[i] * (runs_preamp ? input_gain : K_LOOP_FULL_SCALE_VOLTS);
            }
        }

        const float* upsampled = nullptr;
        {
            SD_ZONE_GROUP(regions::K_UPSAMPLE_ZONE, regions::K_GROUP);
            upsampled = oversampler_->upsample(scratch_base_.data(), frames);
        }
        {
            SD_ZONE_GROUP(regions::K_LOOP_ZONE, regions::K_GROUP);
            for (std::uint32_t i = 0; i < oversampled_frames; ++i)
            {
                const float loop = runs_preamp
                                       ? render_preamp(upsampled[i], pre_gain_scalar, post_gain)
                                       : upsampled[i];
                scratch_oversampled_[i] = runs_power_amp ? render_power_amp(loop) : loop;
            }
        }
        NewtonRaphsonSolver::Tally newton_tally;
        v1a_.take_newton_tally(newton_tally);
        v1b_.take_newton_tally(newton_tally);
        v2a_.take_newton_tally(newton_tally);
        v2b_.take_newton_tally(newton_tally);
        v5b_.take_newton_tally(newton_tally);
        v5a_.take_newton_tally(newton_tally);
        v3a_.take_newton_tally(newton_tally);
        phase_inverter_.take_newton_tally(newton_tally);
        power_tube_a_.take_newton_tally(newton_tally);
        power_tube_b_.take_newton_tally(newton_tally);
        note_newton_solves(newton_tally.solves, newton_tally.iteration_caps,
                           newton_tally.non_finite_steps,
                           newton_tally.worst_iterations);
        {
            SD_ZONE_GROUP(regions::K_DOWNSAMPLE_ZONE, regions::K_GROUP);
            oversampler_->downsample(scratch_oversampled_.data(), oversampled_frames,
                                     scratch_base_.data());
        }

        if (!runs_power_amp)
        {
            for (std::uint32_t i = 0; i < frames; ++i)
            {
                output[i] = scratch_base_[i] / K_LOOP_FULL_SCALE_VOLTS;
            }
            return;
        }

        {
            SD_ZONE_GROUP(regions::K_POST_ZONE, regions::K_GROUP);
            // Both feedback shelves are linear, so they run after the decimator.
            for (std::uint32_t i = 0; i < frames; ++i)
            {
                const float shelved = presence_shelf_.process_sample(scratch_base_[i]);
                scratch_base_[i] =
                    resonance_shelf_.process_sample(shelved) * K_POST_GAIN_UNITY_GAIN;
            }
        }

        // Cabinet convolution is the sushidsp.cabinet node's; the dry signal goes straight out.
        for (std::uint32_t i = 0; i < frames; ++i)
        {
            output[i] = scratch_base_[i];
        }

        // The clamp is a safety rail on the output; see modules/nodes/amp5051/README.md.
        {
            SD_ZONE_GROUP(regions::K_CLAMP_ZONE, regions::K_GROUP);
            note_output_clamp(apply_output_safety_clamp(output, frames, output_gain));
        }
    }

    std::uint32_t Amp5051::latency_samples() const
    {
        return oversampler_ ? oversampler_->latency_samples() : 0;
    }

    const char* Amp5051::type_id() const
    {
        return "sushidsp.amp5051";
    }

    PortLayout Amp5051::ports() const
    {
        return {1, 1};
    }

    void Amp5051::reset()
    {
        Biquad* const filters[] = {&input_low_pass_,    &c6_coupling_,
                                   &pre_gain_peaker_,   &c2_coupling_,
                                   &c1_coupling_,       &c48_low_pass_,
                                   &c57_coupling_,      &c56_coupling_,
                                   &c52_coupling_,      &c11_coupling_,
                                   &c49_coupling_,      &v1a_cathode_shelf_,
                                   &v1b_cathode_shelf_, &v2b_cathode_shelf_,
                                   &v3a_cathode_shelf_, &v1b_grid_miller_,
                                   &v2a_grid_miller_,   &v2b_grid_miller_,
                                   &v5b_grid_miller_,   &v5a_grid_miller_,
                                   &v3a_grid_miller_,   &phase_inverter_grid_miller_,
                                   &presence_shelf_};
        for (Biquad* filter : filters)
        {
            filter->reset();
        }

        TriodeStage* const triodes[] = {&v1a_, &v1b_, &v2a_, &v2b_,
                                        &v5b_, &v5a_, &v3a_, &phase_inverter_};
        for (TriodeStage* triode : triodes)
        {
            triode->reset();
        }

        tone_stack_.reset();
        power_tube_a_.reset();
        power_tube_b_.reset();
        output_transformer_.reset();
        sag_.reset();
        resonance_shelf_.reset();
        if (oversampler_)
        {
            oversampler_->reset();
        }
    }

    void Amp5051::set_pre_gain(float normalized)
    {
        pre_gain_.set_target(std::clamp(normalized, 0.0f, 1.0f));
    }
    void Amp5051::set_low(float normalized)
    {
        low_.set_target(std::clamp(normalized, 0.0f, 1.0f));
    }
    void Amp5051::set_mid(float normalized)
    {
        mid_.set_target(std::clamp(normalized, 0.0f, 1.0f));
    }
    void Amp5051::set_high(float normalized)
    {
        high_.set_target(std::clamp(normalized, 0.0f, 1.0f));
    }
    void Amp5051::set_resonance(float normalized)
    {
        resonance_.set_target(std::clamp(normalized, 0.0f, 1.0f));
    }
    void Amp5051::set_presence(float normalized)
    {
        presence_.set_target(std::clamp(normalized, 0.0f, 1.0f));
    }

    void Amp5051::set_power_tube_grid_bias_mismatch_volts(float volts)
    {
        power_tube_grid_bias_mismatch_volts_ = volts;
    }

    void Amp5051::set_post_gain(float decibels)
    {
        post_gain_db_ = std::clamp(decibels, K_MIN_POST_GAIN_DB, K_MAX_POST_GAIN_DB);
        post_gain_.set_target(decibels_to_gain(post_gain_db_));
    }

    void Amp5051::set_input_trim(float decibels)
    {
        input_trim_db_ = std::clamp(decibels, K_MIN_INPUT_TRIM_DB, K_MAX_INPUT_TRIM_DB);
        input_trim_gain_.set_target(decibels_to_gain(input_trim_db_));
    }

    void Amp5051::set_output(float decibels)
    {
        output_db_ = std::clamp(decibels, K_MIN_OUTPUT_DB, K_MAX_OUTPUT_DB);
        output_gain_.set_target(decibels_to_gain(output_db_));
    }

    std::size_t Amp5051::triode_stage_count() const
    {
        return K_TRIODE_STAGE_COUNT;
    }

    float Amp5051::grid_excursion_peak_volts(std::size_t stage) const
    {
        const TriodeStage* const stages[K_TRIODE_STAGE_COUNT] = {
            &v1a_, &v1b_, &v2a_, &v2b_, &v5b_, &v5a_, &v3a_, &phase_inverter_};
        return stage < K_TRIODE_STAGE_COUNT ? stages[stage]->peak_grid_excursion_volts() : 0.0f;
    }

    bool Amp5051::tone_stack_is_dirty() const
    {
        return std::fabs(low_.target() - applied_low_) > K_COEFFICIENT_EPSILON ||
               std::fabs(mid_.target() - applied_mid_) > K_COEFFICIENT_EPSILON ||
               std::fabs(high_.target() - applied_high_) > K_COEFFICIENT_EPSILON ||
               std::fabs(presence_.target() - applied_presence_) > K_COEFFICIENT_EPSILON ||
               std::fabs(resonance_.target() - applied_resonance_) > K_COEFFICIENT_EPSILON;
    }

    const ParameterTable<Amp5051, 9>& Amp5051::parameters()
    {
        // Row order is a contract; rows are only appended; see modules/nodes/amp5051/README.md.
        static const ParameterTable<Amp5051, 9> table{{{
            {{"pre_gain", "Pre Gain", 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""},
             [](Amp5051& n, float v)
             {
                 n.set_pre_gain(v);
             },
             [](const Amp5051& n)
             {
                 return n.pre_gain_.target();
             }},
            {{"low", "Low", 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""},
             [](Amp5051& n, float v)
             {
                 n.set_low(v);
             },
             [](const Amp5051& n)
             {
                 return n.low_.target();
             }},
            {{"mid", "Mid", 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""},
             [](Amp5051& n, float v)
             {
                 n.set_mid(v);
             },
             [](const Amp5051& n)
             {
                 return n.mid_.target();
             }},
            {{"high", "High", 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""},
             [](Amp5051& n, float v)
             {
                 n.set_high(v);
             },
             [](const Amp5051& n)
             {
                 return n.high_.target();
             }},
            {{"post_gain", "Post Gain", K_MIN_POST_GAIN_DB, K_MAX_POST_GAIN_DB, 0.0f,
              ParamKind::Decibel, "dB"},
             [](Amp5051& n, float v)
             {
                 n.set_post_gain(v);
             },
             [](const Amp5051& n)
             {
                 return n.post_gain_db_;
             }},
            {{"resonance", "Resonance", 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""},
             [](Amp5051& n, float v)
             {
                 n.set_resonance(v);
             },
             [](const Amp5051& n)
             {
                 return n.resonance_.target();
             }},
            {{"presence", "Presence", 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""},
             [](Amp5051& n, float v)
             {
                 n.set_presence(v);
             },
             [](const Amp5051& n)
             {
                 return n.presence_.target();
             }},
            {{"input_trim", "Input Trim", K_MIN_INPUT_TRIM_DB, K_MAX_INPUT_TRIM_DB, 0.0f,
              ParamKind::Decibel, "dB"},
             [](Amp5051& n, float v)
             {
                 n.set_input_trim(v);
             },
             [](const Amp5051& n)
             {
                 return n.input_trim_db_;
             }},
            {{"output", "Output", K_MIN_OUTPUT_DB, K_MAX_OUTPUT_DB, 0.0f, ParamKind::Decibel, "dB"},
             [](Amp5051& n, float v)
             {
                 n.set_output(v);
             },
             [](const Amp5051& n)
             {
                 return n.output_db_;
             }},
        }}};
        return table;
    }

    float Amp5051::get_parameter(const char* id) const
    {
        return parameters().read(*this, id);
    }

    void Amp5051::set_parameter_for_control_thread(const char* id, float value)
    {
        parameters().write(*this, id, value);
    }

    void Amp5051::set_parameter_for_audio_thread(std::uint16_t index, float value)
    {
        parameters().write(*this, index, value);
    }

    namespace
    {
        std::unique_ptr<AudioNode> make_amp5051(const PrepareInfo&)
        {
            return std::make_unique<Amp5051>();
        }
    } // namespace

    const NodeDescriptor& amp5051_descriptor()
    {
        static const NodeDescriptor descriptor{
            "sushidsp.amp5051",
            "5051",
            Amp5051::parameters().descriptors(),
            Amp5051::parameters().count(),
            PortLayout{1, 1},
            &make_amp5051,
        };
        return descriptor;
    }
} // namespace SushiDSP
