/**************************************************************************/
/* test_workbench_page.cpp                                                */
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
 * @file test_workbench_page.cpp
 * @brief Tests the page a person opens a piece of gear on.
 * @author Mustafa Garip
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/gear_fronts.hpp"
#include "ui/workbench_page.hpp"

namespace
{
    constexpr ui::Vec2 K_PAGE{1130.0f, 490.0f};

    /// @brief Points at the knob of the first part of the page.
    constexpr ui::Vec2 K_FIRST_PART{30.0f, 105.0f};

    /// @brief Points at the button of the first socket that loads code into it.
    constexpr ui::Vec2 K_FIRST_LOAD{1067.0f, 106.0f};

    /// @brief Holds the page over a pedal with a changed part and a program.
    class Small_WorkbenchPage : public TestSupport::EditedRig
    {
        protected:
            Small_WorkbenchPage() : pedal_(slot_in(StageKind::Preamp))
            {
                programs().add("double", TestSupport::scaling_program(2.0f));
                SushiDSP::GearDesign design = rig_.gear_design(pedal_);
                design.name = "My drive";
                design.programs[rig_.gear_inside(pedal_).value().sockets.front().id] =
                    TestSupport::code_file("double");
                std::string reason;
                EXPECT_TRUE(rig_.set_gear_design(pedal_, design, reason)) << reason;
                screen_.show();
            }

            SlotId pedal_;
            ui::GearFronts fronts_;
            ui::WorkbenchPage page_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    const GearItem& item = gear("sushidsp.tubedreamer");
                    page_.draw(canvas, K_PAGE,
                               {pedal_, fronts_.on(rig_)(pedal_, item).name,
                                fronts_.inside(pedal_, item, rig_)},
                               rig_, shelf_);
                }};
    };
} // namespace

TEST_F(Small_WorkbenchPage, ATurnedPartIsHeardWhenThePointerLetsGo)
{
    const std::string part = rig_.gear_inside(pedal_).value().parts.front().id;

    screen_.drag(K_FIRST_PART, {K_FIRST_PART.x, K_FIRST_PART.y - 20.0f});

    EXPECT_EQ(rig_.gear_design(pedal_).parts.count(part), 1u);
}

TEST_F(Small_WorkbenchPage, TheCodeInASocketIsNamedOnIt)
{
    EXPECT_TRUE(screen_.shows("double"));
}

TEST_F(Small_WorkbenchPage, CodeIsLookedForBesideTheBakedGearAtFirst)
{
    screen_.click(K_FIRST_LOAD);

    EXPECT_TRUE(screen_.shows("Load your code"));
    EXPECT_TRUE(screen_.shows(shelf_.folder()));
}

TEST_F(Small_WorkbenchPage, AllStockTakesTheCodeOut)
{
    screen_.click("All stock");

    EXPECT_TRUE(rig_.gear_design(pedal_).programs.empty());
    EXPECT_EQ(rig_.gear_design(pedal_).name, "My drive");
}

TEST_F(Small_WorkbenchPage, StockAndMineTurnTheChangesOffAndOn)
{
    screen_.click(screen_.place_of("Stock"));
    const bool stock = rig_.plays_stock(pedal_);

    screen_.click("Mine");

    EXPECT_TRUE(stock);
    EXPECT_FALSE(rig_.plays_stock(pedal_));
}
