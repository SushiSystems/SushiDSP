/**************************************************************************/
/* triode_operating_point.hpp                                             */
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
 * @file triode_operating_point.hpp
 * @brief Declares the solve that turns a 12AX7 stage's resistors into its bias, gain and swing.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <SushiDSP/foundation/circuits/models/triode_kind.hpp>
#include <SushiDSP/foundation/circuits/stages/plate_swing.hpp>

namespace SushiDSP
{
    /// @brief The tube, the resistors and the supply of one common-cathode stage.
    struct TriodeCircuit
    {
            double supply_volts;          ///< The supply node the plate resistor hangs from.
            double plate_resistor_ohms;   ///< The plate resistor.
            double cathode_resistor_ohms; ///< The cathode resistor.
            double driven_load_ohms;      ///< The load behind the coupling capacitor; 0 is none.
            double follower_resistor_ohms = 0.0; ///< The cathode resistor of a follower whose grid
                                                 ///< sits on the plate; 0 is no follower.
            TriodeKind tube = TriodeKind::Type12AX7; ///< The tube in the socket.
    };

    /// @brief Where a stage rests, and the tube's small-signal figures at that point.
    struct TriodeOperatingPoint
    {
            double plate_current_amps;    ///< The idle plate current.
            double cathode_volts;         ///< The cathode against ground.
            double plate_volts;           ///< The plate against ground.
            double amplification_factor;  ///< The local mu.
            double plate_resistance_ohms; ///< The local plate resistance.
    };

    /// @brief A stage's transfer from its grid to its plate, as TriodeStage takes it.
    struct TriodeTransfer
    {
            float conduction_bias_volts; ///< Minus the grid excursion that brings Vgk to zero.
            float gain;                  ///< The inverting mid-band gain.
            PlateSwing plate_swing;      ///< The plate's travel to cut-off and to Vgk = 0.
    };

    /// @brief Solves a self-biased triode's resting point on the Koren law. Control thread only.
    /// @pre Every resistor and the supply are positive.
    [[nodiscard]] TriodeOperatingPoint solve_triode_operating_point(const TriodeCircuit& circuit);

    /// @brief Solves the transfer a stage has with its cathode seeing @p cathode_impedance_ohms.
    /// Control thread only.
    /// @param cathode_impedance_ohms The impedance from the cathode to ground at signal
    /// frequencies; 0 for a fully bypassed cathode.
    [[nodiscard]] TriodeTransfer solve_triode_transfer(const TriodeCircuit& circuit,
                                                       const TriodeOperatingPoint& point,
                                                       double cathode_impedance_ohms);
} // namespace SushiDSP
