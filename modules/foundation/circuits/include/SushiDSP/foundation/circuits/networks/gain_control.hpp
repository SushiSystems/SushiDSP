/**************************************************************************/
/* gain_control.hpp                                                       */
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
 * @file gain_control.hpp
 * @brief Declares the gain potentiometer between two stages with every part around it.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <cstddef>

#include <SushiDSP/foundation/circuits/linear_network.hpp>
#include <SushiDSP/foundation/circuits/networks/first_order_impedance.hpp>

namespace SushiDSP
{
    /// @brief The parts from one plate through a volume pot to the next grid. A part of 0 is one
    /// the circuit does not have, except where a precondition asks for it.
    struct GainControlComponents
    {
            FirstOrderImpedance source;      ///< What the driving plate has behind it.
            double coupling_farads;          ///< The coupling capacitor.
            double coupled_shunt_ohms = 0.0; ///< A resistor to ground after the capacitor.
            double series_ohms = 0.0;        ///< The resistor in series with the pot.
            double series_farads = 0.0;      ///< The treble capacitor across it.
            double track_shunt_ohms = 0.0;   ///< A resistor from the pot's top to ground.
            double potentiometer_ohms;       ///< The pot's track.
            double bright_farads = 0.0;      ///< The capacitor from the pot's top to its wiper.
            double bright_shunt_ohms = 0.0;  ///< The resistor beside the bright capacitor.
            double stopper_ohms = 0.0;       ///< The resistor from the wiper to the grid.
            double grid_leak_ohms = 0.0;     ///< The grid's own leak.
            double grid_farads;              ///< The grid's input capacitance.
    };

    /// @brief Solves a gain pot with its source, its bright network and the grid it feeds, so the
    /// treble the wiper's resistance costs follows the knob as it does in the circuit.
    class GainControl
    {
        public:
            /// @brief Builds the network. Control thread only.
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            /// @pre The source, pot, coupling and grid parts are positive.
            GainControl(double sample_rate, const GainControlComponents& components);

            /// @brief Moves the wiper. Audio-thread safe.
            /// @param position The fraction of the track below the wiper, in [0, 1].
            void set_position(double position);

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
            /// @brief The coupling, series treble, bright and grid capacitors.
            static constexpr std::size_t K_STATES = 5;

            /// @brief The discretised network.
            LinearNetwork<K_STATES> network_;
    };
} // namespace SushiDSP
