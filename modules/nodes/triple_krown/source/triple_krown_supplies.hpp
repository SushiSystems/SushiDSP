/**************************************************************************/
/* triple_krown_supplies.hpp                                              */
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
 * @file triple_krown_supplies.hpp
 * @brief Defines what the Triple Krown's stages share: supplies, the source and the send.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/circuits/stages/cathode_follower.hpp>

namespace SushiDSP::TripleKrownParts
{
    /// @brief The supply nodes, in volts, as the related amplifier's sheet measures them.
    struct Supply
    {
            static constexpr double K_C = 418.0; ///< The last gain stage and the inverter.
            static constexpr double K_D = 395.0; ///< The stages between.
            static constexpr double K_E = 379.0; ///< The first stages.
    };

    /// @brief The output resistance of a guitar pickup and its volume pot at rest.
    inline constexpr double K_GUITAR_SOURCE_OHMS = 10000.0;

    /// @brief V5A's follower gain and the send level pot at noon.
    inline constexpr float K_SEND_GAIN = static_cast<float>(0.15 * K_TRIODE12_AX7_FOLLOWER.gain);

    /// @brief V5A's grid leak, two 10 MOhm resistors side by side, and its capacitance.
    inline constexpr double K_SEND_LEAK_OHMS = 5000000.0, K_SEND_FARADS = 10.0e-12;
} // namespace SushiDSP::TripleKrownParts
