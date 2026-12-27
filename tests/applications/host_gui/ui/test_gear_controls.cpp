/**************************************************************************/
/* test_gear_controls.cpp                                                 */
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
 * @file test_gear_controls.cpp
 * @brief Checks that a front and its bar edit the slot they show.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cstring>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/gear_art.hpp"
#include "ui/gear_controls.hpp"
#include "ui/gear_fronts.hpp"

namespace
{
    constexpr ui::Rect K_BAR{600.0f, 600.0f, 300.0f, 38.0f};

    /// @brief Holds the starter overdrive's front at its own size, with its bar beside it.
    class Small_GearControls : public TestSupport::EditedRig
    {
        protected:
            Small_GearControls() : pedal_(slot_in(StageKind::Preamp))
            {
                editor_.toggle_bypass(pedal_);
            }

            /// @brief Returns where a control of the overdrive's panel stands.
            ui::Vec2 control(const char* param_id) const
            {
                const std::vector<ui::ControlPlacement>& controls =
                    ui::panel_of(gear("sushidsp.tubedreamer")).controls;
                return std::find_if(controls.begin(), controls.end(),
                                    [param_id](const ui::ControlPlacement& placed)
                                    {
                                        return std::strcmp(placed.param_id, param_id) == 0;
                                    })
                    ->centre;
            }

            SlotId pedal_;
            ui::GearFronts fronts_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    const ui::FrontOf front_of = fronts_.on(rig_);
                    ui::draw_working_gear(canvas, front_of(pedal_, gear("sushidsp.tubedreamer")),
                                          rig_, editor_, pedal_);
                    ui::gear_bar(canvas, K_BAR, "", rig_, editor_, pedal_);
                }};
    };
} // namespace

TEST_F(Small_GearControls, AKnobOfTheFrontSetsItsParameter)
{
    rig_.set_parameter(pedal_, "drive", 0.5f);
    const ui::Vec2 at = control("drive");

    screen_.drag(at, {at.x, at.y - 30.0f});

    EXPECT_GT(rig_.get_parameter(pedal_, "drive"), 0.5f);
}

TEST_F(Small_GearControls, TheBarsPowerSwitchBypassesTheGear)
{
    screen_.click(ui::Vec2{K_BAR.x + 19.0f, K_BAR.centre().y});

    EXPECT_TRUE(rig_.is_bypassed(pedal_));
}

TEST_F(Small_GearControls, TheBarsLowerStepPutsTheNextGearInTheSlot)
{
    screen_.click(ui::Vec2{K_BAR.x + K_BAR.w - 16.0f, K_BAR.y + 0.75f * K_BAR.h});

    EXPECT_NE(rig_.descriptor_id(slot_in(StageKind::Preamp)), "sushidsp.tubedreamer");
}

TEST_F(Small_GearControls, TheBarNamesTheGear)
{
    EXPECT_TRUE(screen_.shows("Tube Dreamer"));
}
