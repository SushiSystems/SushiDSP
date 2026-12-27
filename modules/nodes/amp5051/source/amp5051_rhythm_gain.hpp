/**************************************************************************/
/* amp5051_rhythm_gain.hpp                                                */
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
 * @file amp5051_rhythm_gain.hpp
 * @brief Declares the rhythm channel's gain pot with its Crunch and Bright networks.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/linear_network.hpp>
#include <SushiDSP/foundation/circuits/networks/first_order_impedance.hpp>

namespace SushiDSP::Amp5051Parts
{
    /// @brief Where the rhythm channel's two switches stand.
    struct RhythmSwitches
    {
            bool crunch; ///< The 470 kOhm shorted to 2.2 kOhm, the 39 kOhm leg lifted.
            bool bright; ///< The 2.2 MOhm beside the 470 pF shorted.
    };

    /// @brief Solves the network from V1A's plate to V1B's grid in the rhythm channel.
    class RhythmGain
    {
        public:
            /// @brief Builds the network. Control thread only.
            /// @param bench Hands out the parts and the rate the stages run at.
            /// @param source What V1A drives the network through.
            /// @param grid_farads V1B's input capacitance.
            RhythmGain(AmplifierBench& bench, const RhythmSwitches& switches,
                       const FirstOrderImpedance& source, double grid_farads);

            /// @brief Moves the wiper. Audio-thread safe.
            /// @param position The electrical position in [0, 1]; 1 is wide open.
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
            /// @brief The coupling, series, bright, leg, pot and grid capacitors.
            static constexpr std::size_t K_STATES = 7;

            /// @brief The discretised network.
            LinearNetwork<K_STATES> network_;
    };
} // namespace SushiDSP::Amp5051Parts
