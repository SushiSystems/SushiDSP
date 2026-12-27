/**************************************************************************/
/* long_tailed_pair_circuit.cpp                                           */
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
 * @file long_tailed_pair_circuit.cpp
 * @brief Implements the phase inverter's operating point from its resistors.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/stages/long_tailed_pair_circuit.hpp>

#include <SushiDSP/foundation/circuits/stages/triode_operating_point.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Returns one half with the shared resistors doubled, since both halves' current
        /// runs through them, and the tail counted with the plate, since the grids return above it.
        TriodeCircuit half_circuit(const LongTailedPairCircuit& circuit, double plate_ohms)
        {
            return TriodeCircuit{circuit.supply_volts,
                                 plate_ohms + 2.0 * circuit.tail_ohms,
                                 2.0 * circuit.cathode_ohms,
                                 0.0,
                                 0.0,
                                 circuit.tube};
        }

        /// @brief Solves one half's swing around the shared resting current.
        LongTailedPairHalf make_half(const LongTailedPairCircuit& circuit,
                                     const TriodeOperatingPoint& point, double plate_ohms,
                                     double source_ohms, double leak_ohms)
        {
            const double load =
                plate_ohms * circuit.driven_load_ohms / (plate_ohms + circuit.driven_load_ohms);
            const TriodeCircuit signal{
                circuit.supply_volts, load, 2.0 * circuit.cathode_ohms, 0.0, 0.0, circuit.tube};
            const TriodeTransfer transfer = solve_triode_transfer(signal, point, 0.0);
            return LongTailedPairHalf{static_cast<float>(load), static_cast<float>(source_ohms),
                                      static_cast<float>(leak_ohms), transfer.plate_swing};
        }
    } // namespace

    LongTailedPair make_long_tailed_pair(const LongTailedPairCircuit& circuit)
    {
        const double mean_plate_ohms = 0.5 * (circuit.plate_a_ohms + circuit.plate_b_ohms);
        const TriodeOperatingPoint point =
            solve_triode_operating_point(half_circuit(circuit, mean_plate_ohms));
        const LongTailedPairTube tube{static_cast<float>(point.amplification_factor),
                                      static_cast<float>(point.plate_resistance_ohms),
                                      -static_cast<float>(point.cathode_volts),
                                      K_TRIODE12_AX7_GRID_CONDUCTION};
        return LongTailedPair(tube,
                              make_half(circuit, point, circuit.plate_a_ohms, circuit.source_a_ohms,
                                        circuit.grid_leak_a_ohms),
                              make_half(circuit, point, circuit.plate_b_ohms, circuit.source_b_ohms,
                                        circuit.grid_leak_b_ohms),
                              static_cast<float>(circuit.tail_ohms),
                              static_cast<float>(circuit.cathode_ohms));
    }
} // namespace SushiDSP
