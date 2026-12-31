/**************************************************************************/
/* test_cabinet_finish.cpp                                                */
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
 * @file test_cabinet_finish.cpp
 * @brief Checks the coverings a cabinet can take.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <set>
#include <string>

#include <gtest/gtest.h>

#include "stock_cabinets.hpp"
#include "ui/cabinet_finish.hpp"

namespace
{
    /// @brief Holds an amplifier's colors that no covering has.
    constexpr ui::PanelSkin K_AMPLIFIER{1, 2, 3, 4, 5, 6};

    /// @brief Returns the ids of every covering.
    std::set<std::string> ids()
    {
        std::set<std::string> listed;
        for (const ui::CabinetFinish& finish : ui::cabinet_finishes())
        {
            listed.insert(finish.id);
        }
        return listed;
    }
} // namespace

TEST(Small_CabinetFinish, NoTwoCoveringsShareAnId)
{
    EXPECT_EQ(ids().size(), ui::K_CABINET_FINISH_COUNT);
}

TEST(Small_CabinetFinish, ACabinetWithoutACoveringOfItsOwnIsDressedLikeTheAmplifier)
{
    EXPECT_EQ(&ui::skin_of("", K_AMPLIFIER), &K_AMPLIFIER);
}

TEST(Small_CabinetFinish, ACoveringNoOneKnowsIsDressedLikeTheAmplifier)
{
    EXPECT_EQ(&ui::skin_of("velvet", K_AMPLIFIER), &K_AMPLIFIER);
}

TEST(Small_CabinetFinish, ACoveringHasItsOwnColors)
{
    const ui::CabinetFinish& last = ui::cabinet_finishes().back();

    EXPECT_EQ(&ui::skin_of(last.id, K_AMPLIFIER), &last.skin);
}

TEST(Small_CabinetFinish, EveryCoveringOfAReadyMadeCabinetIsOffered)
{
    const std::set<std::string> offered = ids();

    EXPECT_TRUE(std::all_of(stock_cabinets().begin(), stock_cabinets().end(),
                            [&offered](const StockCabinetFigures& figures)
                            {
                                return figures.is_plain || offered.count(figures.finish) == 1;
                            }));
}
