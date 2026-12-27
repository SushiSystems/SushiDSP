/**************************************************************************/
/* triode_kind.hpp                                                        */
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
 * @file triode_kind.hpp
 * @brief Lists the triodes that fit a preamplifier's socket.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <SushiDSP/foundation/circuits/models/koren_triode.hpp>

namespace SushiDSP
{
    /// @brief Names a double triode with the 12AX7's base.
    enum class TriodeKind : std::uint8_t
    {
        Type12AX7,
        Type5751,
        Type12AT7,
        Type12AY7,
        Type12AU7
    };

    /// @brief What sets one kind of triode apart in a common-cathode stage.
    struct TriodeFigures
    {
            const char* name;               ///< The name on the glass.
            KorenFigures law;               ///< The plate law.
            double grid_cathode_picofarads; ///< The capacitance from the grid to the cathode.
            double grid_plate_picofarads;   ///< The capacitance from the grid to the plate.
    };

    /// @brief Returns a triode's figures.
    [[nodiscard]] const TriodeFigures& triode_figures(TriodeKind kind);

    /// @brief Lists the names of the triodes in the order of TriodeKind.
    [[nodiscard]] const std::vector<std::string>& triode_names();
} // namespace SushiDSP
