/**************************************************************************/
/* test_response_list.cpp                                                 */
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
 * @file test_response_list.cpp
 * @brief Tests the list of a cabinet's responses and the order they are put in.
 * @author Mustafa Garip
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/response_list.hpp"

namespace
{
    /// @brief Returns a cabinet of three responses named one, two and three.
    SushiDSP::CabinetDesign three()
    {
        SushiDSP::CabinetDesign design;
        design.responses.resize(3);
        design.responses[0].name = "one";
        design.responses[1].name = "two";
        design.responses[2].name = "three";
        return design;
    }

    /// @brief Returns the names of the responses in their order.
    std::vector<std::string> order_of(const SushiDSP::CabinetDesign& design)
    {
        std::vector<std::string> names;
        for (const SushiDSP::CabinetResponse& response : design.responses)
        {
            names.push_back(response.name);
        }
        return names;
    }

    /// @brief Names an order.
    using Order = std::vector<std::string>;

    /// @brief Holds the list over a cabinet of three responses.
    class Small_ResponseList : public TestSupport::RigProductsInMemoryRoomFiles
    {
        protected:
            Small_ResponseList() : rig_(rig({48000.0, 64, 1})), design_(three())
            {
                add_wav("x.wav", {0.5f, 0.25f}, 48000.0);
                design_.responses[0].file = "memory/x.wav";
                design_.responses[1].file = "memory/x.wav";
                design_.responses[2].file = "memory/x.wav";
                screen_.show();
            }

            RigController rig_;
            SushiDSP::CabinetDesign design_;
            bool changed_ = false;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    const ui::ListEdit edit = ui::draw_response_list(
                        canvas, {0.0f, 100.0f, 1130.0f, 300.0f}, rig_, design_);
                    changed_ = changed_ || edit.changed;
                }};
    };
} // namespace

TEST(Small_MoveResponse, AResponseGoesDownInFrontOfTheGapNamed)
{
    SushiDSP::CabinetDesign design = three();

    EXPECT_TRUE(ui::move_response(design, 0, 2));

    EXPECT_EQ(order_of(design), (Order{"two", "one", "three"}));
}

TEST(Small_MoveResponse, AResponseGoesUpToTheTop)
{
    SushiDSP::CabinetDesign design = three();

    EXPECT_TRUE(ui::move_response(design, 2, 0));

    EXPECT_EQ(order_of(design), (Order{"three", "one", "two"}));
}

TEST(Small_MoveResponse, TheGapsAroundAResponseLeaveItWhereItIs)
{
    SushiDSP::CabinetDesign design = three();

    EXPECT_FALSE(ui::move_response(design, 1, 1));
    EXPECT_FALSE(ui::move_response(design, 1, 2));

    EXPECT_EQ(order_of(design), (Order{"one", "two", "three"}));
}

TEST(Small_MoveResponse, WhatIsNotThereIsNotMoved)
{
    SushiDSP::CabinetDesign design = three();

    EXPECT_FALSE(ui::move_response(design, 3, 0));
    EXPECT_FALSE(ui::move_response(design, 0, 4));
}

TEST_F(Small_ResponseList, ARowDraggedUnderTheLastOneBecomesTheLast)
{
    screen_.drag(screen_.place_of("one"), {150.0f, 100.0f + 3.0f * 50.0f - 5.0f});

    EXPECT_EQ(order_of(design_), (Order{"two", "three", "one"}));
    EXPECT_TRUE(changed_);
}

TEST_F(Small_ResponseList, ARowDraggedOverTheFirstOneBecomesTheFirst)
{
    screen_.drag(screen_.place_of("three"), {150.0f, 105.0f});

    EXPECT_EQ(order_of(design_), (Order{"three", "one", "two"}));
}

TEST_F(Small_ResponseList, ARowLetGoOutsideTheListStaysWhereItIs)
{
    screen_.drag(screen_.place_of("one"), {150.0f, 700.0f});

    EXPECT_EQ(order_of(design_), (Order{"one", "two", "three"}));
    EXPECT_FALSE(changed_);
}

TEST_F(Small_ResponseList, TheArrowsMoveARowByOne)
{
    // The two arrows stand at the right end of the row, the lower one moves it down.
    screen_.click(ui::Vec2{1130.0f - 16.0f - 38.0f + 12.0f, 100.0f + 32.0f});

    EXPECT_EQ(order_of(design_), (Order{"two", "one", "three"}));
}
