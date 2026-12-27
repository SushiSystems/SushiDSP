/**************************************************************************/
/* coupled_divider.hpp                                                    */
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
 * @file coupled_divider.hpp
 * @brief Declares the coupling capacitor, divider and grid load between two gain stages.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <cstddef>

#include <SushiDSP/foundation/circuits/linear_network.hpp>
#include <SushiDSP/foundation/circuits/networks/first_order_impedance.hpp>

namespace SushiDSP
{
    /// @brief The parts between one plate and the next grid. A resistor or capacitor of 0 is a
    /// part the circuit does not have, except the source and shunt resistors.
    struct CoupledDividerComponents
    {
            FirstOrderImpedance source;      ///< What the driving plate has behind it.
            double source_farads = 0.0;      ///< The capacitor from the driving plate to ground.
            double coupling_farads;          ///< The coupling capacitor.
            double coupled_shunt_ohms = 0.0; ///< A resistor to ground after the coupling capacitor.
            double series_ohms = 0.0;        ///< The divider's upper resistor.
            double series_farads = 0.0;      ///< The treble capacitor across it.
            double shunt_ohms = 0.0;         ///< The divider's lower resistor.
            double shunt_farads = 0.0;       ///< The capacitor across it.
            double stopper_ohms = 0.0;       ///< The resistor from the divider to the grid.
            double grid_leak_ohms = 0.0;     ///< The grid's own leak, after the stopper.
            double grid_farads;              ///< The grid's input capacitance.
    };

    /// @brief Solves the network from one plate to the next grid with every part loading the rest.
    class CoupledDivider
    {
        public:
            /// @brief Builds the network. Control thread only.
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            /// @pre The coupling and grid capacitors and the source resistor are positive, and the
            /// shunt or the grid leak is.
            CoupledDivider(double sample_rate, const CoupledDividerComponents& components);

            /// @brief Processes one sample from the plate's open-circuit voltage to the grid.
            float process_sample(float plate_volts)
            {
                return network_.process_sample(plate_volts);
            }

            /// @brief Discharges every capacitor.
            void reset()
            {
                network_.reset();
            }

        private:
            /// @brief The plate, coupling, treble, shunt and grid capacitors.
            static constexpr std::size_t K_STATES = 6;

            /// @brief The discretised network.
            LinearNetwork<K_STATES> network_;
    };
} // namespace SushiDSP
