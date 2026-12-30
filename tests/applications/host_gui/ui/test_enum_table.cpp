/**************************************************************************/
/* test_enum_table.cpp                                                    */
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
 * @file test_enum_table.cpp
 * @brief Checks the test a table passes when it holds one row for each value of an enum, in order.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "ui/enum_table.hpp"

namespace
{
    /// @brief Names three values.
    enum class Fruit
    {
        Apple,
        Pear,
        Plum
    };

    /// @brief Holds one row.
    struct Row
    {
            Fruit fruit; ///< Names the value.
    };

    constexpr Row K_IN_ORDER[] = {{Fruit::Apple}, {Fruit::Pear}, {Fruit::Plum}};
    constexpr Row K_SWAPPED[] = {{Fruit::Apple}, {Fruit::Plum}, {Fruit::Pear}};
    constexpr Row K_WITH_A_HOLE[] = {{Fruit::Apple}, {Fruit::Plum}};
} // namespace

TEST(Small_EnumTable, RowsInTheEnumsOrderPass)
{
    EXPECT_TRUE(ui::is_in_enum_order(K_IN_ORDER, &Row::fruit));
}

TEST(Small_EnumTable, SwappedRowsAndAMissingRowFail)
{
    EXPECT_FALSE(ui::is_in_enum_order(K_SWAPPED, &Row::fruit));
    EXPECT_FALSE(ui::is_in_enum_order(K_WITH_A_HOLE, &Row::fruit));
}
