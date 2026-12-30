/**************************************************************************/
/* tube_dreamer_circuits.hpp                                              */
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
 * @file tube_dreamer_circuits.hpp
 * @brief Declares the TD808's two DK blocks, their component values and their nonlinear ports.
 * @author Mustafa Garip
 */

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include <SushiDSP/foundation/circuits/models/silicon_diode.hpp>
#include <SushiDSP/foundation/math/dk/dk_circuit.hpp>
#include <SushiDSP/foundation/math/dk/dk_netlist.hpp>
#include <SushiDSP/foundation/math/dk/linear_port.hpp>

/// @file
/// @brief The TD808's two DK blocks: component values, node numbering, the nonlinear port glue
/// and the knob-to-wiper mappings, described once.
///
/// Both netlists follow docs/reference/spice/td_clip/README.md and td_tone/README.md node for
/// node, because the committed CSVs from those schematics are what the block tests null
/// against. A value that drifts from its README makes those nulls meaningless.
namespace SushiDSP::tube_dreamer_circuits
{
    /// @brief Node numbering of docs/reference/spice/td_clip, node for node; 0 is ground.
    ///
    /// kClipNodeFeedbackMiddle is the one node the reference does not have: it splits Rf into its
    /// fixed 51 kOhm part and its 500 kOhm rheostat part, which is how a three-terminal
    /// DkNetlist::potentiometer expresses a two-terminal variable resistor (phase 7 step 3 plan, ruling 2).
    enum ClipNodeIndex : std::size_t
    {
        kClipNodeSource = 1,
        kClipNodeInput = 2,
        kClipNodeOutput = 3,
        kClipNodeInverting = 4,
        kClipNodeGroundLeg = 5,
        kClipNodeFeedbackMiddle = 6
    };

    inline constexpr double K_INPUT_FARADS = 1.0e-6;        ///< Cin (td_clip README).
    inline constexpr double K_INPUT_LEAK_OHMS = 510.0e3;    ///< Rin (td_clip README).
    inline constexpr double K_FEEDBACK_FIXED_OHMS = 51.0e3; ///< Rf's fixed part (td_clip README).
    inline constexpr double K_DRIVE_POT_OHMS = 500.0e3;     ///< Rf's Drive part (td_clip README).
    inline constexpr double K_FEEDBACK_FARADS = 51.0e-12;   ///< Cf (td_clip README).
    inline constexpr double K_GROUND_LEG_OHMS = 4700.0;     ///< Rg (td_clip README).
    inline constexpr double K_GROUND_LEG_FARADS = 47.0e-9;  ///< Cg (td_clip README).

    /// @brief One diode's zero-bias junction capacitance, from d1n914.sub's Cjo.
    ///
    /// The SPICE model carries it, so every LTspice run of td_clip has 4 pF across each diode and
    /// 8 pF in parallel with Cf. With Cf alone the DK block is 1.15 dB off the reference at
    /// 20 kHz; with the two junctions folded in it is 0.004 dB off across the whole sweep.
    /// SPICE varies its junction capacitance with the diode voltage and this one does not, so at
    /// the clipping excursion the pair is 8.9 pF rather than 8.0 and the feedback pole sits
    /// 1.6 % low (phase 7 step 3 plan, ruling 3).
    inline constexpr double K_DIODE_JUNCTION_FARADS = 4.0e-12;

    /// @brief Node numbering of docs/reference/spice/td_tone, node for node; 0 is ground.
    enum ToneNodeIndex : std::size_t
    {
        kToneNodeSource = 1,
        kToneNodeFilter = 2,
        kToneNodeWiper = 3,
        kToneNodeLegMiddle = 4,
        kToneNodeInverting = 5,
        kToneNodeStageOutput = 6,
        kToneNodeOutputMiddle = 7,
        kToneNodeLevelTop = 8,
        kToneNodeOutput = 9
    };

    inline constexpr double K_INPUT_SERIES_OHMS = 1.0e3;     ///< R7 (td_tone README).
    inline constexpr double K_INPUT_SHUNT_FARADS = 220.0e-9; ///< C5 (td_tone README).
    inline constexpr double K_BIAS_RETURN_OHMS = 10.0e3;     ///< R9 (td_tone README).
    inline constexpr double K_TONE_POT_OHMS = 20.0e3;        ///< Tone pot (td_tone README).
    inline constexpr double K_TONE_LEG_FARADS = 220.0e-9;    ///< C6 (td_tone README).
    inline constexpr double K_TONE_LEG_OHMS = 220.0;         ///< R8 (td_tone README).
    inline constexpr double K_FEEDBACK_OHMS = 1.0e3;         ///< R11 (td_tone README).
    inline constexpr double K_OUTPUT_FARADS = 1.0e-6;        ///< C7 (td_tone README).
    inline constexpr double K_OUTPUT_SERIES_OHMS = 1.0e3;    ///< R12 (td_tone README).
    inline constexpr double K_LEVEL_POT_OHMS = 100.0e3;      ///< Level pot (td_tone README).

    /// @brief Wiper position of the level pot, held where the reference holds it.
    ///
    /// td_tone.asc writes the upper section as 100k*(1 - LEVEL) while DkNetlist::potentiometer
    /// makes it ohms * position, so position is 1 - LEVEL and the reference's LEVEL = 1 is
    /// position 0. The shipping Level control stays the calibrated dB output gain phase 6 step 2 defined and
    /// does not drive this pot; the pot is in the netlist so the block is the reference node for
    /// node, and so a later phase can expose it without re-deriving the circuit.
    inline constexpr double K_LEVEL_POT_POSITION = 0.0;

    /// @brief The clip stage's parts, the reference's by default.
    struct ClipComponents
    {
            double input_farads = K_INPUT_FARADS;               ///< Cin.
            double input_leak_ohms = K_INPUT_LEAK_OHMS;         ///< Rin.
            double feedback_fixed_ohms = K_FEEDBACK_FIXED_OHMS; ///< Rf's fixed part.
            double drive_pot_ohms = K_DRIVE_POT_OHMS;           ///< Rf's Drive part.
            double feedback_farads = K_FEEDBACK_FARADS;         ///< Cf.
            double ground_leg_ohms = K_GROUND_LEG_OHMS;         ///< Rg.
            double ground_leg_farads = K_GROUND_LEG_FARADS;     ///< Cg.
    };

    /// @brief The tone stage's parts, the reference's by default.
    struct ToneComponents
    {
            double input_series_ohms = K_INPUT_SERIES_OHMS;   ///< R7.
            double input_shunt_farads = K_INPUT_SHUNT_FARADS; ///< C5.
            double bias_return_ohms = K_BIAS_RETURN_OHMS;     ///< R9.
            double tone_pot_ohms = K_TONE_POT_OHMS;           ///< The tone pot.
            double tone_leg_farads = K_TONE_LEG_FARADS;       ///< C6.
            double tone_leg_ohms = K_TONE_LEG_OHMS;           ///< R8.
            double feedback_ohms = K_FEEDBACK_OHMS;           ///< R11.
            double output_farads = K_OUTPUT_FARADS;           ///< C7.
            double output_series_ohms = K_OUTPUT_SERIES_OHMS; ///< R12.
            double level_pot_ohms = K_LEVEL_POT_OHMS;         ///< The level pot.
    };

    using ClipNetlist = dk::DkNetlist<3, 1, 1, 1>;
    using ClipCircuit = dk::DkCircuit<3, 1, 1, 1>;
    using ToneNetlist = dk::DkNetlist<3, 0, 1, 1>;
    using ToneCircuit = dk::DkCircuit<3, 0, 1, 1>;

    /// @brief The step, relative to one volt plus the port voltage, that ends a solve of the clip
    /// stage; modules/nodes/tubedreamer/README.md holds what it leaves in the output.
    inline constexpr double K_CLIP_STEP_TOLERANCE = 1.0e-5;

    /// @brief The clip stage's nonlinear port: an antiparallel diode pair across the feedback.
    ///
    /// Both diodes stand across the same two nodes, so one voltage drives them and the port is one
    /// branch, whether the two are alike or not.
    struct DiodePairPort
    {
            SiliconDiode diode{};   ///< D1, its anode at the op-amp output.
            SiliconDiode reverse{}; ///< D2, its anode at the summing junction.

            /// @brief Evaluates the pair's current and conductance at one port voltage.
            /// @param v The voltage across D1, anode to cathode, in volts.
            /// @param i Receives D1's current less D2's, in amperes.
            /// @param j Receives the sum of the two conductances, in siemens.
            void currents_and_jacobian(const std::array<double, 1>& v, std::array<double, 1>& i,
                                       std::array<std::array<double, 1>, 1>& j) const
            {
                double reverse_amps = 0.0;
                double reverse_siemens = 0.0;
                diode.current_and_jacobian(v[0], i[0], j[0][0]);
                reverse.current_and_jacobian(-v[0], reverse_amps, reverse_siemens);
                i[0] -= reverse_amps;
                j[0][0] += reverse_siemens;
            }

            /// @brief Moves the last sample's port voltage to where Newton reaches the next root in
            /// a few steps, however far the circuit has moved (modules/nodes/tubedreamer/README.md).
            /// @param open_circuit The port's voltage while no current flows, in volts.
            /// @param feedback The port voltage one ampere through the pair adds, below zero.
            /// @param v In: the last sample's port voltage. Out: the voltage to start from.
            void starting_voltages(const std::array<double, 1>& open_circuit,
                                   const std::array<std::array<double, 1>, 1>& feedback,
                                   std::array<double, 1>& v) const
            {
                const double reach = std::fabs(open_circuit[0]);
                if (!(reach > 0.0))
                {
                    return;
                }
                const bool forward = open_circuit[0] > 0.0;
                const double held = std::clamp(forward ? v[0] : -v[0], 0.0, 0.5 * reach);
                const double amps = (reach - held) / -feedback[0][0];
                const double start = std::min(reach, (forward ? diode : reverse).voltage(amps));
                v[0] = forward ? start : -start;
            }
    };

    /// @brief The empty nonlinear port a purely linear DK block is stepped with: the math module's own.
    using LinearPort = dk::LinearPort;

    /// @brief Builds the td_clip netlist, node for node against the block's component table.
    ///
    /// The drive pot is wired as the rheostat the pedal wires it as, its wiper tied to the
    /// summing junction, so the dead wiper-to-b section stamps nothing: both its terminals are
    /// the same node (phase 7 step 3 plan, ruling 2).
    /// @param netlist Receives the description; any previous contents are overwritten.
    /// @param parts The components, the reference's by default.
    /// @return The drive rheostat's index, for DkCircuit::set_potentiometer.
    inline std::size_t build_clip_block(ClipNetlist& netlist, const ClipComponents& parts = {})
    {
        netlist = ClipNetlist{};
        netlist.node_count = kClipNodeFeedbackMiddle;

        netlist.voltage_source(kClipNodeSource, 0);
        netlist.capacitor(kClipNodeSource, kClipNodeInput, parts.input_farads);
        netlist.resistor(kClipNodeInput, 0, parts.input_leak_ohms);

        netlist.resistor(kClipNodeOutput, kClipNodeFeedbackMiddle, parts.feedback_fixed_ohms);
        netlist.capacitor(kClipNodeOutput, kClipNodeInverting,
                          parts.feedback_farads + 2.0 * K_DIODE_JUNCTION_FARADS);
        netlist.nonlinear(kClipNodeOutput, kClipNodeInverting);

        netlist.resistor(kClipNodeInverting, kClipNodeGroundLeg, parts.ground_leg_ohms);
        netlist.capacitor(kClipNodeGroundLeg, 0, parts.ground_leg_farads);

        netlist.nullor(kClipNodeInput, kClipNodeInverting, kClipNodeOutput, 0);
        netlist.output(kClipNodeOutput, 0);

        return netlist.potentiometer(kClipNodeFeedbackMiddle, kClipNodeInverting,
                                     kClipNodeInverting, parts.drive_pot_ohms);
    }

    /// @brief The two wiper indices build_tone_block() hands back.
    struct TonePotentiometers
    {
            std::size_t tone = 0;  ///< The 20 kOhm tone pot.
            std::size_t level = 0; ///< The 100 kOhm level pot, held at K_LEVEL_POT_POSITION.
    };

    /// @brief Builds the td_tone netlist, node for node against the block's component table.
    ///
    /// The op-amp is non-inverting: the nullor senses the filter node against the inverting
    /// input and K_FEEDBACK_OHMS closes the loop, so the tone pot's inverting-side section and the
    /// 220 nF / 220 Ohm leg are the stage's gain leg.
    /// @param netlist Receives the description; any previous contents are overwritten.
    /// @return Both wiper indices, for DkCircuit::set_potentiometer.
    inline TonePotentiometers build_tone_block(ToneNetlist& netlist,
                                               const ToneComponents& parts = {})
    {
        netlist = ToneNetlist{};
        netlist.node_count = kToneNodeOutput;

        netlist.voltage_source(kToneNodeSource, 0);
        netlist.resistor(kToneNodeSource, kToneNodeFilter, parts.input_series_ohms);
        netlist.capacitor(kToneNodeFilter, 0, parts.input_shunt_farads);
        netlist.resistor(kToneNodeFilter, 0, parts.bias_return_ohms);

        TonePotentiometers pots;
        pots.tone = netlist.potentiometer(kToneNodeFilter, kToneNodeWiper, kToneNodeInverting,
                                          parts.tone_pot_ohms);
        netlist.capacitor(kToneNodeWiper, kToneNodeLegMiddle, parts.tone_leg_farads);
        netlist.resistor(kToneNodeLegMiddle, 0, parts.tone_leg_ohms);

        netlist.resistor(kToneNodeInverting, kToneNodeStageOutput, parts.feedback_ohms);
        netlist.nullor(kToneNodeFilter, kToneNodeInverting, kToneNodeStageOutput, 0);

        netlist.capacitor(kToneNodeStageOutput, kToneNodeOutputMiddle, parts.output_farads);
        netlist.resistor(kToneNodeOutputMiddle, kToneNodeLevelTop, parts.output_series_ohms);
        pots.level =
            netlist.potentiometer(kToneNodeLevelTop, kToneNodeOutput, 0, parts.level_pot_ohms);
        netlist.output(kToneNodeOutput, 0);

        return pots;
    }

    /// @brief Converts the Drive knob to the rheostat's wiper position.
    ///
    /// td_clip.asc writes Rf as 51k + DRIVE*500k and the rheostat's live section is
    /// ohms * position, so the mapping is the identity and the reference's DRIVE steps compare
    /// directly against knob values. No audio taper this phase (phase 7 step 3 plan, ruling 9).
    /// @param drive Normalised Drive knob, 0 to 1.
    /// @return The wiper position.
    inline double drive_to_position(double drive)
    {
        return drive;
    }

    /// @brief Converts the Tone knob to the tone pot's wiper position.
    ///
    /// td_tone.asc measures TONE from the op-amp's + input, where the wiper leg only cuts
    /// treble, towards the - input, where it becomes the gain leg and boosts it, so TONE = 1 is
    /// bright and the mapping is the identity. Neither end stop is degenerate on the corrected
    /// network, so the travel is the whole track. No audio taper this phase (phase 7 step 3 plan, ruling 9).
    /// @param tone Normalised Tone knob, 0 (dark) to 1 (bright).
    /// @return The wiper position.
    inline double tone_to_position(double tone)
    {
        return tone;
    }
} // namespace SushiDSP::tube_dreamer_circuits
