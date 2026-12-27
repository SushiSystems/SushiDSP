/**************************************************************************/
/* drawn_triode.cpp                                                       */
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
 * @file drawn_triode.cpp
 * @brief Implements a triode stage given by its measured figures.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/amplifier/drawn_triode.hpp>

#include <SushiDSP/foundation/circuits/stages/miller_input_capacitance.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief The circuit of K_TRIODE12_AX7_INVERTER82K_PLATE: the supply, one plate resistor,
        /// the resistor the two cathodes share and the tail below it.
        constexpr double K_INVERTER_SUPPLY_VOLTS = 360.0, K_INVERTER_PLATE_OHMS = 82000.0;
        constexpr double K_INVERTER_CATHODE_OHMS = 470.0, K_INVERTER_TAIL_OHMS = 10000.0;

        /// @brief Solves where a stage rests, its tail counted with its plate.
        TriodeOperatingPoint rest_of(const DrawnTriode& stage)
        {
            TriodeCircuit resting = stage.circuit;
            resting.plate_resistor_ohms += stage.tail_ohms;
            return solve_triode_operating_point(resting);
        }

        /// @brief Solves a stage's transfer on the Koren law.
        TriodeTransfer transfer_of(const DrawnTriode& stage)
        {
            return solve_triode_transfer(
                stage.circuit, rest_of(stage),
                stage.cathode_bypassed ? 0.0 : stage.circuit.cathode_resistor_ohms);
        }

        /// @brief Reports whether two stages are the same circuit.
        bool same_circuit(const DrawnTriode& one, const DrawnTriode& other)
        {
            return one.circuit.tube == other.circuit.tube &&
                   one.circuit.supply_volts == other.circuit.supply_volts &&
                   one.circuit.plate_resistor_ohms == other.circuit.plate_resistor_ohms &&
                   one.circuit.cathode_resistor_ohms == other.circuit.cathode_resistor_ohms &&
                   one.tail_ohms == other.tail_ohms;
        }

        /// @brief Moves the measured figures by what the law gives between two circuits.
        void follow(const DrawnTriode& from, DrawnTriode& to)
        {
            if (same_circuit(from, to))
            {
                return;
            }
            const TriodeTransfer before = transfer_of(from);
            const TriodeTransfer after = transfer_of(to);
            to.cathode_bias_volts *= after.conduction_bias_volts / before.conduction_bias_volts;
            to.gain *= after.gain / before.gain;
            to.plate_swing.headroom_to_supply_volts *= after.plate_swing.headroom_to_supply_volts /
                                                       before.plate_swing.headroom_to_supply_volts;
            to.plate_swing.headroom_to_bottom_volts *= after.plate_swing.headroom_to_bottom_volts /
                                                       before.plate_swing.headroom_to_bottom_volts;
        }

        /// @brief Returns what an inverter's tail takes back, 1 + Rt / (Rt + (ra + Ra) / (mu + 1)).
        double tail_degeneration(const DrawnTriode& half)
        {
            const TriodeOperatingPoint rest = rest_of(half);
            const double tail = 0.5 * (half.tail_ohms + half.circuit.cathode_resistor_ohms);
            const double cathode = (rest.plate_resistance_ohms + half.circuit.plate_resistor_ohms) /
                                   (rest.amplification_factor + 1.0);
            return 1.0 + tail / (tail + cathode);
        }

        /// @brief Fits the tube, the supply and the plate resistor.
        void fit_plate(const PartGroup& fit, TriodeCircuit& circuit)
        {
            circuit.tube = fit.choice("tube", "Tube", triode_names(), circuit.tube);
            circuit.supply_volts =
                fit.figure("supply", "Supply", PartKind::Voltage, circuit.supply_volts);
            circuit.plate_resistor_ohms =
                fit.resistor("plate_resistor", "Plate resistor", circuit.plate_resistor_ohms);
        }
    } // namespace

    DrawnTriode fitted(PartBench& bench, const std::string& group, DrawnTriode drawn)
    {
        const DrawnTriode stock = drawn;
        const PartGroup fit(bench, group);
        fit_plate(fit, drawn.circuit);
        drawn.circuit.cathode_resistor_ohms = fit.resistor("cathode_resistor", "Cathode resistor",
                                                           drawn.circuit.cathode_resistor_ohms);
        follow(stock, drawn);
        return drawn;
    }

    TriodeStage make_triode_stage(const DrawnTriode& drawn)
    {
        return TriodeStage(drawn.source_ohms, drawn.grid_leak_ohms, drawn.cathode_bias_volts,
                           drawn.gain, K_TRIODE12_AX7_GRID_CONDUCTION, drawn.plate_swing);
    }

    double plate_impedance_ohms(const DrawnTriode& drawn)
    {
        const double tube = rest_of(drawn).plate_resistance_ohms;
        const double resistor = drawn.circuit.plate_resistor_ohms;
        return tube * resistor / (tube + resistor);
    }

    double grid_capacitance_farads(const DrawnTriode& drawn)
    {
        const TriodeFigures& tube = triode_figures(drawn.circuit.tube);
        return (tube.grid_cathode_picofarads + tube.grid_plate_picofarads * (1.0 + drawn.gain) +
                K_TRIODE12_AX7_MILLER_CAPACITANCE.stray_wiring_picofarads) *
               1.0e-12;
    }

    double cathode_degeneration(const DrawnTriode& drawn)
    {
        const TriodeOperatingPoint rest = rest_of(drawn);
        return 1.0 + drawn.circuit.cathode_resistor_ohms * (rest.amplification_factor + 1.0) /
                         (rest.plate_resistance_ohms + drawn.circuit.plate_resistor_ohms);
    }

    DrawnInverter drawn_inverter(const SingleTriodeInverter& figures, float source_ohms,
                                 float grid_leak_ohms)
    {
        return {
            {{K_INVERTER_SUPPLY_VOLTS, K_INVERTER_PLATE_OHMS, 2.0 * K_INVERTER_CATHODE_OHMS, 0.0},
             2.0 * K_INVERTER_TAIL_OHMS,
             true,
             source_ohms,
             grid_leak_ohms,
             figures.cathode_bias_volts,
             figures.gain,
             figures.plate_swing},
            figures.input_degeneration};
    }

    DrawnInverter fitted(PartBench& bench, DrawnInverter drawn)
    {
        const DrawnTriode stock = drawn.triode;
        const PartGroup fit(bench, "Phase inverter");
        fit_plate(fit, drawn.triode.circuit);

        // Both halves' current runs through the shared resistors, so one half sees them doubled.
        drawn.triode.circuit.cathode_resistor_ohms =
            2.0 * fit.resistor("cathode_resistor", "Cathode resistor",
                               0.5 * drawn.triode.circuit.cathode_resistor_ohms);
        drawn.triode.tail_ohms =
            2.0 * fit.resistor("tail_resistor", "Tail resistor", 0.5 * drawn.triode.tail_ohms);
        if (!same_circuit(stock, drawn.triode))
        {
            follow(stock, drawn.triode);
            drawn.input_degeneration *=
                static_cast<float>(tail_degeneration(drawn.triode) / tail_degeneration(stock));
        }
        return drawn;
    }
} // namespace SushiDSP
