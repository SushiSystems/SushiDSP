/**************************************************************************/
/* test_cabinet_question.cpp                                              */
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
 * @file test_cabinet_question.cpp
 * @brief Tests the question whether a new amplifier takes its own cabinet.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/cabinet_question.hpp"

namespace
{
    /// @brief Holds the starter rig and the question over it.
    class Small_CabinetQuestion : public TestSupport::EditedRig
    {
        protected:
            /// @brief Puts an amplifier with another cabinet of its own into the chain.
            void change_amplifier()
            {
                chain_.exchange(slot_in(StageKind::Amplifier), gear("sushidsp.amp5051"));
                screen_.show();
            }

            /// @brief Returns how the cabinet in the chain is built.
            SushiDSP::CabinetBuild build() const
            {
                return rig_.cabinet_design(slot_in(StageKind::Cabinet)).build.value();
            }

            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas&)
                                                {
                                                    ui::draw_cabinet_question(chain_, cabinets_);
                                                }};
    };

    /// @brief Holds the same rig for a case that solves a box.
    class Medium_CabinetQuestion : public Small_CabinetQuestion
    {
    };
} // namespace

TEST_F(Small_CabinetQuestion, NothingIsAskedBeforeAnAmplifierChanges)
{
    EXPECT_FALSE(screen_.shows("Which cabinet?"));
}

TEST_F(Small_CabinetQuestion, TheOldCabinetStaysWhenItIsKept)
{
    const SushiDSP::CabinetBuild before = build();
    change_amplifier();

    screen_.click("Keep the old one");

    EXPECT_EQ(build(), before);
    EXPECT_FALSE(screen_.shows("Which cabinet?"));
}

TEST_F(Medium_CabinetQuestion, TheAmplifiersOwnCabinetComesWhenItIsTaken)
{
    change_amplifier();

    screen_.click("Take the 5051 4x12");

    EXPECT_EQ(build(), stock_build(StockCabinet::FiftyFiftyOne));
    EXPECT_FALSE(screen_.shows("Which cabinet?"));
}

TEST_F(Small_CabinetQuestion, EscapeKeepsTheOldCabinet)
{
    const SushiDSP::CabinetBuild before = build();
    change_amplifier();

    screen_.press(ImGuiKey_Escape);

    EXPECT_EQ(build(), before);
    EXPECT_FALSE(cabinets_.cabinet_offer().has_value());
}
