/**************************************************************************/
/* gear_codec.hpp                                                         */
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
 * @file gear_codec.hpp
 * @brief Declares how a design stands in a preset and in a package.
 * @author Mustafa Garip
 */

#pragma once

#include <nlohmann/json_fwd.hpp>

#include <SushiDSP/session/gear_package/gear_design.hpp>

namespace SushiDSP
{
    /// @brief Holds the largest module a design carries, in bytes.
    inline constexpr std::size_t K_LARGEST_MODULE_BYTES = 8u * 1024u * 1024u;

    /// @brief Writes a design. What is empty is left out; a module is written in Base64.
    nlohmann::json gear_to_json(const GearDesign& design);

    /// @brief Reads what gear_to_json() wrote. A part whose value is not a number, and a program
    /// whose module is not Base64 or too large, is left out.
    GearDesign gear_from_json(const nlohmann::json& object);
} // namespace SushiDSP
