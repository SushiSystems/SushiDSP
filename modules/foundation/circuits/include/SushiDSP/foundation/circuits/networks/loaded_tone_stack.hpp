/**************************************************************************/
/* loaded_tone_stack.hpp                                                  */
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
 * @file loaded_tone_stack.hpp
 * @brief Declares a three-knob tone stack solved together with the volume pot and grid it feeds.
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
    /// @brief Names where a stack's middle capacitor lands.
    enum class MiddleFeed : std::uint8_t
    {
        TrackTop, /**< On the middle pot's top, the pot a rheostat to ground. */
        Wiper     /**< On the middle pot's wiper, its track between the bass pot and ground. */
    };

    /// @brief The parts of a tone stack from its source to the next grid. A part of 0 is one the
    /// circuit does not have, except where a precondition asks for it.
    struct LoadedToneStackComponents
    {
            FirstOrderImpedance source;       ///< What the stack is driven through.
            double source_shunt_ohms = 0.0;   ///< A resistor from the stack's input to ground.
            double source_shunt_farads = 0.0; ///< A capacitor from the stack's input to ground.
            double source_shunt_series_ohms = 0.0; ///< The resistor in series with it.
            double treble_farads;                  ///< The treble capacitor.
            double slope_ohms;                     ///< The slope resistor.
            double bass_farads;                    ///< The bass capacitor.
            double middle_farads;                  ///< The middle capacitor.
            double treble_pot_ohms;                ///< The treble pot's track.
            double treble_foot_ohms = 0.0;         ///< The resistor from treble to bass pot.
            double bass_pot_ohms;                  ///< The bass rheostat's track.
            double middle_pot_ohms;                ///< The middle pot's track.
            double middle_shunt_ohms = 0.0;        ///< A resistor beside the middle pot's track.
            MiddleFeed middle_feed;                ///< Where the middle capacitor lands.
            double wiper_shunt_ohms = 0.0;         ///< The wiper leg's resistor to ground.
            double wiper_shunt_farads = 0.0;       ///< The leg's capacitor; 0 is no leg.
            double wiper_shunt_pot_ohms = 0.0; ///< The leg's rheostat, a passive presence control.
            double series_ohms = 0.0;          ///< The resistor from wiper to volume.
            double volume_pot_ohms;            ///< The volume pot's track.
            double bright_farads = 0.0;        ///< The volume pot's bright capacitor.
            double volume_shunt_ohms = 0.0;    ///< A resistor beside the volume pot's track.
            double stopper_ohms = 0.0;         ///< The resistor from the wiper to the grid.
            double grid_leak_ohms = 0.0;       ///< The grid's own leak.
            double grid_farads;                ///< The grid's input capacitance.
    };

    /// @brief The electrical positions of a stack's pots, tapers already applied, each in [0, 1].
    struct ToneStackPositions
    {
            double treble;            ///< 1 puts the wiper on the treble capacitor.
            double middle;            ///< 1 is the whole track.
            double bass;              ///< 1 is the whole track.
            double volume;            ///< 1 is wide open.
            double wiper_shunt = 0.0; ///< 1 is the leg's whole rheostat, the least treble cut.
    };

    /// @brief Solves a treble, middle and bass stack with its source, its volume pot and its grid.
    class LoadedToneStack
    {
        public:
            /// @brief Builds the network. Control thread only.
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            /// @pre Every part without a default is positive.
            LoadedToneStack(double sample_rate, const LoadedToneStackComponents& components);

            /// @brief Moves the pots. Audio-thread safe.
            void set_positions(const ToneStackPositions& positions);

            /// @brief Processes one sample from the source's open-circuit voltage to the grid.
            float process_sample(float source_volts)
            {
                return network_.process_sample(source_volts);
            }

            /// @brief Discharges every capacitor.
            void reset()
            {
                network_.reset();
            }

        private:
            /// @brief The source, treble, bass, middle, wiper leg, bright and grid capacitors.
            static constexpr std::size_t K_STATES = 8;

            /// @brief Where the middle capacitor lands, which decides the middle pot's sense.
            MiddleFeed middle_feed_;

            /// @brief The discretised network.
            LinearNetwork<K_STATES> network_;
    };
} // namespace SushiDSP
