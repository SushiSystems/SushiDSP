/**************************************************************************/
/* cabinet_codec.hpp                                                      */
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
 * @file cabinet_codec.hpp
 * @brief Declares how a cabinet's recipe is written into a preset or a package.
 * @author Mustafa Garip
 */

#pragma once

#include <nlohmann/json_fwd.hpp>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

namespace SushiDSP
{
    /// @brief Writes a cabinet's recipe. What stands at rest is left out.
    nlohmann::json cabinet_to_json(const CabinetDesign& design);

    /// @brief Reads what cabinet_to_json() wrote and holds every setting inside its range.
    /// @param object The object; a key of another type than expected reads as at rest.
    CabinetDesign cabinet_from_json(const nlohmann::json& object);
} // namespace SushiDSP
