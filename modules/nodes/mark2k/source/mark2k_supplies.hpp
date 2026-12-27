/**************************************************************************/
/* mark2k_supplies.hpp                                                    */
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
 * @file mark2k_supplies.hpp
 * @brief Defines the supply nodes and the loop network's parts both Mark IIK channels share.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

namespace SushiDSP::Mark2kParts
{
    /// @brief The factory sheet's supply nodes, in volts.
    struct Supply
    {
            static constexpr double K_C = 397.0; ///< Every stage but the first two.
            static constexpr double K_D = 382.0; ///< V1A and V1B.
    };

    /// @brief The parts between V2A's plate and the effects loop's send.
    struct LoopNetwork
    {
            static constexpr double K_COUPLING_FARADS = 0.047e-6; ///< From V2A's plate.
            static constexpr double K_SERIES_OHMS = 47000.0;      ///< To the lead master's node.
            static constexpr double K_SEND_OHMS = 150000.0;       ///< From there to the send.
            static constexpr double K_SHUNT_OHMS = 4273.0;        ///< 4.7 kOhm beside 47 kOhm.
            static constexpr double K_GRID_FARADS = 220.0e-12;    ///< V2B's grid and its 120 pF.
    };

    /// @brief V2A: 100 kOhm from C over a bare 1.5 kOhm.
    inline constexpr BiasedTriodeComponents K_V2A{
        {Supply::K_C, 100000.0, 1500.0, 0.0}, {}, 85000.0, 201000.0};

    /// @brief What V2A's grid hangs on besides the channels: 680 kOhm and 47 pF.
    inline constexpr double K_V2A_GRID_OHMS = 680000.0, K_V2A_GRID_FARADS = 47.0e-12;

    /// @brief The bridge from V1B's plate to V2A's grid.
    inline constexpr double K_BRIDGE_OHMS = 3300000.0, K_BRIDGE_FARADS = 20.0e-12;

    /// @brief V1B's coupling capacitor and the 100 kOhm behind it.
    inline constexpr double K_V1B_COUPLING_FARADS = 0.047e-6, K_V1B_COUPLED_OHMS = 100000.0;
} // namespace SushiDSP::Mark2kParts
