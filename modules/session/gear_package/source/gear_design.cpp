/**************************************************************************/
/* gear_design.cpp                                                        */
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
 * @file gear_design.cpp
 * @brief Implements what a design is compared by.
 * @author Mustafa Garip
 */

#include <SushiDSP/session/gear_package/gear_design.hpp>

#include <tuple>

namespace SushiDSP
{
    bool operator==(const GearProgramFile& left, const GearProgramFile& right)
    {
        const bool same_module =
            left.module == right.module ||
            (left.module != nullptr && right.module != nullptr && *left.module == *right.module);
        return left.name == right.name && same_module;
    }

    bool operator==(const GearDesign& left, const GearDesign& right)
    {
        const auto fields = [](const GearDesign& design)
        {
            return std::tie(design.name, design.author, design.licence, design.notes, design.base,
                            design.parts, design.programs, design.knobs);
        };
        return fields(left) == fields(right);
    }

    bool is_stock_circuit(const GearDesign& design)
    {
        return design.parts.empty() && design.programs.empty();
    }
} // namespace SushiDSP
