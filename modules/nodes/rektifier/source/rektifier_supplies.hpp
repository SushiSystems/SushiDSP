/**************************************************************************/
/* rektifier_supplies.hpp                                                 */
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
 * @file rektifier_supplies.hpp
 * @brief Defines the supply nodes and the parts the Rektifier's preamp voices share.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

namespace SushiDSP::Rektifiers
{
    /// @brief The factory sheet's supply nodes, in volts.
    struct Supply
    {
            static constexpr double K_C = 435.0; ///< V3 and the phase inverter.
            static constexpr double K_D = 394.0; ///< V1b and V2.
            static constexpr double K_E = 413.0; ///< V1a.
    };

    /// @brief The 1 uF and 100 ohms across V1a's, V2a's and V3a's cathode resistors.
    inline constexpr CathodeBypass K_SHARED_BYPASS{1.0e-6, 100.0};

    /// @brief The output resistance of a guitar pickup and its volume pot at rest.
    inline constexpr double K_GUITAR_SOURCE_OHMS = 10000.0;

    /// @brief V1a, which every channel starts with: 220 kOhm from E, 1.8 kOhm at the cathode.
    inline constexpr BiasedTriodeComponents K_V1A{
        {Supply::K_E, 220000.0, 1800.0, 0.0}, K_SHARED_BYPASS, K_GUITAR_SOURCE_OHMS, 100000.0};

    /// @brief The phase inverter's coupling capacitor and the grid leak a master pot drives.
    inline constexpr double K_INVERTER_GRID_LEAK_OHMS = 1000000.0;

    /// @brief What the phase inverter's grid adds to a master pot's wiper.
    inline constexpr double K_INVERTER_GRID_FARADS = 60.0e-12;
} // namespace SushiDSP::Rektifiers
