/**************************************************************************/
/* mark5k_tone_network.hpp                                                */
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
 * @file mark5k_tone_network.hpp
 * @brief Declares the tone stack of each Mark VK channel with the gain pot or divider behind it.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <string>

#include <SushiDSP/foundation/circuits/linear_network.hpp>
#include <SushiDSP/foundation/circuits/networks/first_order_impedance.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>
#include <SushiDSP/foundation/core/part_bench.hpp>

namespace SushiDSP::Mark5kParts
{
    /// @brief The parts from one plate through a channel's tone stack to V1B's grid. A part of 0
    /// is one the channel does not have.
    struct ToneNetworkComponents
    {
            FirstOrderImpedance source;       ///< What the driving plate has behind it.
            double input_ohms = 0.0;          ///< The resistor before the stack.
            double input_farads = 0.0;        ///< The capacitor across it.
            double shelf_ohms = 0.0;          ///< The resistor of the leg at the stack's input.
            double shelf_farads = 0.0;        ///< The capacitor of that leg.
            double treble_farads = 0.0;       ///< The treble capacitor.
            double slope_ohms = 0.0;          ///< The slope resistor.
            double bass_farads = 0.0;         ///< The bass capacitor.
            bool bass_on_treble_foot = false; ///< Whether it lands above the foot resistor.
            double middle_farads = 0.0;       ///< The middle capacitor.
            double treble_pot_ohms = 0.0;     ///< The treble pot's track.
            double foot_ohms = 0.0;           ///< From the treble pot's foot to the bass pot.
            double bass_pot_ohms = 0.0;       ///< The bass rheostat's track.
            double middle_pot_ohms = 0.0;     ///< The middle rheostat's track.
            double series_ohms = 0.0;         ///< From the treble wiper to the output pot's top.
            double bypass_farads = 0.0;       ///< From the treble pot's top to the output pot's.
            double top_farads = 0.0;          ///< From the output pot's top to ground.
            double output_pot_ohms = 0.0;     ///< The gain pot, or the fixed divider's total.
            double bright_farads = 0.0;       ///< Across the output pot's upper part.
            double wiper_shunt_ohms = 0.0;    ///< From the output's wiper to ground.
            double stopper_ohms = 0.0;        ///< From the wiper to the grid.
            double grid_farads = 0.0;         ///< The grid's input capacitance.
    };

    /// @brief Returns the drawing's parts with a person's changes, each noted on the bench.
    [[nodiscard]] ToneNetworkComponents fitted(PartBench& bench, const std::string& group,
                                               ToneNetworkComponents drawn);

    /// @brief Solves one channel's tone stack with everything around it.
    class ToneNetwork
    {
        public:
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            ToneNetwork(double sample_rate, const ToneNetworkComponents& components);

            /// @brief Moves the pots. Audio-thread safe.
            void set_positions(const ToneStackPositions& positions);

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
            /// @brief One per capacitor of ToneNetworkComponents, the source's included.
            static constexpr std::size_t K_STATES = 10;

            /// @brief The discretised network.
            LinearNetwork<K_STATES> network_;
    };
} // namespace SushiDSP::Mark5kParts
