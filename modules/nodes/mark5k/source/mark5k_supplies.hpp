/**************************************************************************/
/* mark5k_supplies.hpp                                                    */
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
 * @file mark5k_supplies.hpp
 * @brief Defines the supply nodes and the parts the Mark VK's channels share.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>

#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

#include "mark5k_parameters.hpp"

namespace SushiDSP::Mark5kParts
{
    /// @brief The factory sheet's supply nodes, in volts; the relays move C and E per channel.
    struct Supply
    {
            static constexpr double K_C1 = 376.0; ///< Node C with channel 1 on.
            static constexpr double K_C2 = 378.0; ///< Node C with channel 2 on.
            static constexpr double K_C3 = 410.0; ///< Node C with channel 3 on.
            static constexpr double K_E1 = 370.0; ///< Node E with channel 1 on.
            static constexpr double K_E2 = 334.0; ///< Node E with channel 2 on.
            static constexpr double K_E3 = 405.0; ///< Node E with channel 3 on.
    };

    /// @brief The output resistance of a guitar pickup and its volume pot at rest.
    inline constexpr double K_GUITAR_SOURCE_OHMS = 10000.0;

    /// @brief The 0.47 uF across V1A's and V1B's cathodes with the 15 uF switched beside it.
    inline constexpr CathodeBypass K_FULL_BYPASS{15.47e-6, 0.0};

    /// @brief The 0.47 uF alone.
    inline constexpr CathodeBypass K_LEAN_BYPASS{0.47e-6, 0.0};

    /// @brief Returns V1B on one channel's node E: 100 kOhm over 1.5 kOhm.
    constexpr BiasedTriodeComponents v1b_parts(double supply_volts, const CathodeBypass& bypass)
    {
        return {{supply_volts, 100000.0, 1500.0, 0.0}, bypass, 150000.0, 88000.0};
    }

    /// @brief Returns V3A on one channel's node C: 100 kOhm over 1.5 kOhm.
    constexpr BiasedTriodeComponents v3a_parts(double supply_volts, const CathodeBypass& bypass,
                                               double plate_load_ohms)
    {
        return {{supply_volts, 100000.0, 1500.0, 0.0}, bypass, 100000.0, plate_load_ohms};
    }

    /// @brief Returns the electrical position of one channel's audio-taper pot.
    inline double audio_control(const PanelValues& panel, std::size_t channel, std::size_t control)
    {
        return audio_taper_position(panel[Control::of_channel(channel, control)]);
    }

    /// @brief Returns one channel's three tone pots, all of them audio taper.
    inline ToneStackPositions tone_positions(const PanelValues& panel, std::size_t channel)
    {
        ToneStackPositions positions{};
        positions.treble = audio_control(panel, channel, ChannelControl::K_TREBLE);
        positions.middle = audio_control(panel, channel, ChannelControl::K_MIDDLE);
        positions.bass = audio_control(panel, channel, ChannelControl::K_BASS);
        return positions;
    }
} // namespace SushiDSP::Mark5kParts
