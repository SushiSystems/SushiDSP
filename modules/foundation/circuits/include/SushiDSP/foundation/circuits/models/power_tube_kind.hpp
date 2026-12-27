/**************************************************************************/
/* power_tube_kind.hpp                                                    */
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
 * @file power_tube_kind.hpp
 * @brief Lists the power tubes that fit an amplifier's octal sockets.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace SushiDSP
{
    /// @brief Names a power tube.
    enum class PowerTubeKind : std::uint8_t
    {
        EL34,
        Type6L6GC,
        KT88,
        Type6550,
        Type6V6GT
    };

    /// @brief What sets one kind of power tube apart: its data sheet's typical operation as a
    /// single class A tube, from which the three-halves law follows.
    struct PowerTubeFigures
    {
            const char* name;            ///< The name on the glass.
            double grid_volts;           ///< The control grid's bias.
            double screen_volts;         ///< The screen's supply.
            double plate_amps;           ///< The idle plate current.
            double screen_amplification; ///< The amplification from the grid to the screen.
    };

    /// @brief Returns a power tube's figures.
    [[nodiscard]] const PowerTubeFigures& power_tube_figures(PowerTubeKind kind);

    /// @brief Lists the names of the power tubes in the order of PowerTubeKind.
    [[nodiscard]] const std::vector<std::string>& power_tube_names();
} // namespace SushiDSP
