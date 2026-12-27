/**************************************************************************/
/* master_control.hpp                                                     */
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
 * @file master_control.hpp
 * @brief Declares a master volume with the plate before it and the load behind it.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/circuits/linear_network.hpp>
#include <SushiDSP/foundation/circuits/networks/first_order_impedance.hpp>

namespace SushiDSP
{
    /// @brief Names how a master pot is wired.
    enum class MasterWiring : std::uint8_t
    {
        Divider, /**< The load hangs on the wiper. */
        Rheostat /**< The pot shunts the signal to ground. */
    };

    /// @brief The parts from one plate through a master to its load. A part of 0 is absent.
    struct MasterControlComponents
    {
            MasterWiring wiring = MasterWiring::Divider; ///< How the pot is wired.
            FirstOrderImpedance source;                  ///< What the driving plate has behind it.
            double coupling_farads = 0.0;                ///< The coupling capacitor.
            double series_ohms = 0.0;                    ///< Before the pot.
            double leg_farads = 0.0;                     ///< A treble leg from the pot's top.
            double leg_ohms = 0.0;                       ///< The leg's resistor.
            double leg_pot_ohms = 0.0;                   ///< The leg's rheostat, a presence.
            double pot_ohms = 0.0;                       ///< The pot's track.
            double load_series_ohms = 0.0;               ///< From the pot to the load.
            double load_ohms = 0.0;                      ///< What the master drives.
            double load_farads = 0.0;                    ///< The load's capacitance.
    };

    /// @brief Solves a master volume, a divider or a rheostat to ground.
    class MasterControl
    {
        public:
            /// @brief Builds the network. Control thread only.
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            /// @pre The source, coupling, pot and load parts are positive.
            MasterControl(double sample_rate, const MasterControlComponents& components);

            /// @brief Moves the pots. Audio-thread safe.
            /// @param position The master's electrical position in [0, 1]; 1 is loudest.
            /// @param leg_position The fraction of the leg's rheostat in circuit, in [0, 1].
            void set_position(double position, double leg_position = 0.0);

            /// @brief Processes one sample from the plate's open-circuit voltage to the load.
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
            /// @brief The coupling, leg and load capacitors.
            static constexpr std::size_t K_STATES = 4;

            /// @brief How the pot is wired, which decides its sense.
            MasterWiring wiring_;

            /// @brief The discretised network.
            LinearNetwork<K_STATES> network_;
    };
} // namespace SushiDSP
