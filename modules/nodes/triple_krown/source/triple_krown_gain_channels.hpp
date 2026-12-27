/**************************************************************************/
/* triple_krown_gain_channels.hpp                                         */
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
 * @file triple_krown_gain_channels.hpp
 * @brief Declares the parts channels 2 and 3 of the Triple Krown have in common.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>

#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/networks/gain_control.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

#include "triple_krown_supplies.hpp"

namespace SushiDSP::TripleKrownParts
{
    /// @brief V3A, the first stage of both: 100 kOhm from E over 2.7 kOhm and 0.68 uF.
    inline constexpr BiasedTriodeComponents K_V3A{{Supply::K_E, 100000.0, 2700.0, 0.0},
                                                  {0.68e-6, 0.0},
                                                  68000.0 + K_GUITAR_SOURCE_OHMS,
                                                  535000.0};

    /// @brief A 100 kOhm stage from D over 1.8 kOhm and 1 uF, the one behind the gain pot.
    inline constexpr BiasedTriodeComponents K_DRIVEN_STAGE{
        {Supply::K_D, 100000.0, 1800.0, 0.0}, {1.0e-6, 0.0}, 475000.0, 1100000.0};

    /// @brief Returns V4B: 100 kOhm from C over 825 ohms, a follower on its plate.
    constexpr BiasedTriodeComponents v4b_parts(const CathodeBypass& bypass, double source_ohms)
    {
        return {{Supply::K_C, 100000.0, 825.0, 0.0, 100000.0}, bypass, source_ohms};
    }

    /// @brief Returns a channel's gain pot network with its Tight switch open or closed.
    GainControlComponents gain_parts(bool tight, const BiasedTriodeStage& source,
                                     const BiasedTriodeStage& load);

    /// @brief Returns the 2 nF and the 470 kOhm divider behind the driven stage.
    CoupledDividerComponents interstage_parts(const BiasedTriodeStage& source,
                                              const BiasedTriodeStage& load);

    /// @brief Returns a channel's tone stack, its presence leg and its master.
    /// @param treble_farads The treble capacitor, the one part the two channels differ in.
    LoadedToneStackComponents tone_stack_parts(double treble_farads);

    /// @brief Returns where the panel has one channel's stack, presence and master.
    ToneStackPositions tone_stack_positions(const PanelValues& panel, std::size_t channel);

    /// @brief Returns the electrical position of one channel's gain pot.
    double gain_position(const PanelValues& panel, std::size_t channel);
} // namespace SushiDSP::TripleKrownParts
