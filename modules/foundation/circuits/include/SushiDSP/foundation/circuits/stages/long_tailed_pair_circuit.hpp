/**************************************************************************/
/* long_tailed_pair_circuit.hpp                                           */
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
 * @file long_tailed_pair_circuit.hpp
 * @brief Declares the solve that turns a phase inverter's resistors into a LongTailedPair.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <SushiDSP/foundation/circuits/models/triode_kind.hpp>
#include <SushiDSP/foundation/circuits/stages/long_tailed_pair.hpp>

namespace SushiDSP
{
    /// @brief The resistors and the supply around a 12AX7 long-tailed pair, half a driven by the
    /// preamplifier and half b by ground or the feedback.
    struct LongTailedPairCircuit
    {
            double supply_volts;     ///< The supply node both plate resistors hang from.
            double plate_a_ohms;     ///< The driven half's plate resistor.
            double plate_b_ohms;     ///< The other half's plate resistor.
            double driven_load_ohms; ///< Each power tube grid leak a plate drives.
            double cathode_ohms;     ///< From the joined cathodes to the grids' return.
            double tail_ohms;        ///< From the grids' return to ground.
            double source_a_ohms;    ///< What drives grid a when it conducts.
            double grid_leak_a_ohms; ///< Grid a's leak to the grids' return.
            double source_b_ohms;    ///< What drives grid b when it conducts.
            double grid_leak_b_ohms; ///< Grid b's leak to the grids' return.
            TriodeKind tube = TriodeKind::Type12AX7; ///< The tube both halves stand in.
    };

    /// @brief Solves the pair's resting point and builds it. Control thread only.
    /// @pre Every value is positive.
    [[nodiscard]] LongTailedPair make_long_tailed_pair(const LongTailedPairCircuit& circuit);
} // namespace SushiDSP
