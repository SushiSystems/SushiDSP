/**************************************************************************/
/* hv4_output_deck.hpp                                                    */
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
 * @file hv4_output_deck.hpp
 * @brief Declares the HV-4's V3a, V3b, tone stack, channel volume and mix leg.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/hv4/README.md
 */

#pragma once

#include <cstdint>
#include <string>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>
#include <SushiDSP/nodes/hv4/hv4_tone_stack.hpp>

#include "hv4_grid_filter.hpp"
#include "hv4_triodes.hpp"

namespace SushiDSP::Hv4Parts
{
    /// @brief The resistor a channel's volume reaches the mix node through.
    enum class MixLeg : std::uint8_t
    {
        Clean,       /**< Channel 1's 56 kOhm. */
        Lead,        /**< The 680 kOhm of channels 2 and 4. */
        LeadUnloaded /**< Channel 3's 680 kOhm, without its load on the volume pot. */
    };

    /// @brief The resistors from a tone stack to the mix node.
    struct VolumeParts
    {
            double series_ohms; ///< Ahead of the volume pot.
            double pot_ohms;    ///< The volume pot.
            double leg_ohms;    ///< Into the mix node.
            double mix_ohms;    ///< What the three other channels put across the mix node.
    };

    /// @brief Where a channel's tone pots and its volume stand, each in [0, 1].
    struct DeckPositions
    {
            float bass;   ///< The bass pot.
            float middle; ///< The middle pot.
            float treble; ///< The treble pot.
            float volume; ///< The volume pot.
    };

    /// @brief What every channel ends in: V3a, its follower, a tone stack, a volume and a mix leg.
    class OutputDeck
    {
        public:
            /// @param bench Hands out the parts and the rate process_sample() is called at.
            /// @param channel What the parts are noted under, e.g. "Channel 1".
            /// @param v3a The tube as it is fitted.
            /// @param grid_source_ohms See GridFilter.
            OutputDeck(AmplifierBench& bench, const std::string& channel, const GridStage& v3a,
                       double grid_source_ohms, MixLeg leg);

            /// @brief Moves the four pots. Audio-thread safe.
            void set_positions(const DeckPositions& positions);

            /// @brief Processes one sample from R26 to the mix node.
            float process_sample(float input);

            /// @brief Returns the deck to rest.
            void reset();

            /// @brief Adds the Newton solves run since the last call to @p into. Audio thread.
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
            {
                v3a_.take_newton_tally(into);
            }

        private:
            /// @brief Whether the mix leg loads the volume pot's wiper.
            bool loads_wiper_;

            /// @brief The volume and the mix leg as they are fitted.
            VolumeParts volume_;

            /// @brief What the changes make of the unloaded leg's drawn divider.
            float unloaded_change_;

            /// @brief The pot positions the tone stack was last built for, negative at first.
            DeckPositions applied_{-1.0f, -1.0f, -1.0f, -1.0f};

            /// @brief What the volume pot and the mix leg pass together.
            float mix_gain_ = 0.0f;

            /// @brief The corners ahead of V3a.
            GridFilter grid_;

            /// @brief V3a.
            TriodeStage v3a_;

            /// @brief The follower's output capacitor.
            Biquad follower_high_pass_;

            /// @brief The channel's tone stack.
            Hv4ToneStack tone_stack_;
    };
} // namespace SushiDSP::Hv4Parts
