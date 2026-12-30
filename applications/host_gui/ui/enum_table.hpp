/**************************************************************************/
/* enum_table.hpp                                                         */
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
 * @file enum_table.hpp
 * @brief Checks while compiling that a table holds one row for each value of an enum, in order.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>

namespace ui
{
    /// @brief Tells whether every row of a table names the enum's value it stands at.
    /// @tparam Row A type with a member that names the enum's value.
    template <typename Row, typename Enum, std::size_t Count>
    constexpr bool is_in_enum_order(const Row (&rows)[Count], Enum Row::*value) noexcept
    {
        for (std::size_t index = 0; index < Count; ++index)
        {
            if (static_cast<std::size_t>(rows[index].*value) != index)
            {
                return false;
            }
        }
        return true;
    }
} // namespace ui
