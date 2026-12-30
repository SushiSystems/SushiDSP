/**************************************************************************/
/* test_gear_view.cpp                                                     */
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
 * @file test_gear_view.cpp
 * @brief Checks what the gear view shows for a selection and where a click goes.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/gear_fronts.hpp"
#include "ui/gear_view.hpp"

namespace
{
    constexpr ui::Vec2 K_VIEW{1130.0f, 490.0f};

    /// @brief Points at the name on the front of the first pedal of a row drawn at K_VIEW.
    constexpr ui::Vec2 K_FIRST_PEDAL{104.0f, 299.0f};

    /// @brief Holds the gear view over the starter rig.
    class Small_GearView : public TestSupport::EditedRig
    {
        protected:
            ui::GearFronts fronts_;
            ui::GearSide side_ = ui::GearSide::Front;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    ui::draw_gear_view(canvas, K_VIEW, rig_,
                                                                       editor_, fronts_.on(rig_), side_);
                                                }};
    };
} // namespace

TEST_F(Small_GearView, WithoutASelectionItSaysHowToChooseGear)
{
    editor_.remove(slot_in(StageKind::Preamp));
    editor_.remove(slot_in(StageKind::Amplifier));
    editor_.remove(slot_in(StageKind::Cabinet));
    ASSERT_FALSE(editor_.selected().has_value());

    screen_.show();

    EXPECT_TRUE(screen_.shows("Choose gear in the chain"));
}

TEST_F(Small_GearView, ThePedalsOfAStageStandInOneRow)
{
    editor_.place(gear("sushidsp.dt3"), {StageKind::Preamp, 0}, 1);
    editor_.select(slot_in(StageKind::Preamp));

    screen_.show();

    EXPECT_LT(screen_.place_of("Tube Dreamer").x, screen_.place_of("DT-3").x);
}

TEST_F(Small_GearView, AClickOnAnotherPedalOfTheRowSelectsIt)
{
    editor_.place(gear("sushidsp.dt3"), {StageKind::Preamp, 0}, 1);
    editor_.select(slot_in(StageKind::Preamp, 1));

    screen_.click(K_FIRST_PEDAL);

    EXPECT_EQ(editor_.selected(), slot_in(StageKind::Preamp));
}

TEST_F(Small_GearView, ASelectedAmplifierIsShownAlone)
{
    editor_.select(slot_in(StageKind::Amplifier));

    screen_.show();

    EXPECT_TRUE(screen_.shows("JMC 80"));
    EXPECT_FALSE(screen_.shows("Tube Dreamer"));
}

TEST_F(Small_GearView, TheButtonBesideAnAmplifierTurnsItRoundAndBack)
{
    editor_.select(slot_in(StageKind::Amplifier));
    screen_.show();
    const bool level_on_the_front = screen_.shows("Level");

    screen_.click("Rear");
    screen_.show();
    const bool level_on_the_rear = screen_.shows("Level");
    screen_.click("Rear");

    EXPECT_FALSE(level_on_the_front);
    EXPECT_TRUE(level_on_the_rear);
    EXPECT_EQ(side_, ui::GearSide::Front);
}

TEST_F(Small_GearView, OnlyAnAmplifierHasTheButtonThatTurnsItRound)
{
    editor_.select(slot_in(StageKind::Preamp));

    screen_.show();

    EXPECT_FALSE(screen_.shows("Rear"));
}
