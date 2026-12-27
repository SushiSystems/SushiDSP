/**************************************************************************/
/* diode_kind.hpp                                                         */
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
 * @file diode_kind.hpp
 * @brief Lists the diodes that fit a clipper.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <SushiDSP/foundation/circuits/models/silicon_diode.hpp>

namespace SushiDSP
{
    /// @brief Names a clipping diode.
    enum class DiodeKind : std::uint8_t
    {
        Type1N914,
        Type1N4007,
        Type1N34A,
        RedLed
    };

    /// @brief Returns a diode's law.
    /// @see modules/foundation/circuits/README.md, "The diodes"
    [[nodiscard]] SiliconDiode diode_of(DiodeKind kind);

    /// @brief Lists the names of the diodes in the order of DiodeKind.
    [[nodiscard]] const std::vector<std::string>& diode_names();
} // namespace SushiDSP
