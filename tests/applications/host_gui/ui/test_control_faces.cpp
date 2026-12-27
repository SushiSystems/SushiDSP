/**************************************************************************/
/* test_control_faces.cpp                                                 */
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
 * @file test_control_faces.cpp
 * @brief Tests what a press does to each kind of panel control.
 * @author Mustafa Garip & Sushi Systems
 */

#include <utility>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/control_faces.hpp"

namespace
{
    using SushiDSP::ParameterDescriptor;
    using SushiDSP::ParamKind;
    using ui::ControlKind;

    constexpr ui::Vec2 K_AT{200.0f, 200.0f};
    constexpr const char* K_MODES[] = {"Raw", "Vintage", "Modern"};
    constexpr const char* K_CHANNELS[] = {"Rhythm", "Lead"};

    constexpr ParameterDescriptor K_BRIGHT{"bright", "Bright",           0.0f, 1.0f,
                                           0.0f,     ParamKind::Boolean, ""};
    constexpr ParameterDescriptor K_CHANNEL{"channel", "Channel",         0.0f, 1.0f,
                                            0.0f,      ParamKind::Choice, "",   K_CHANNELS};
    constexpr ParameterDescriptor K_MODE{"mode", "Mode", 0.0f, 2.0f, 0.0f, ParamKind::Choice,
                                         "",     K_MODES};

    /// @brief Holds one control in the middle of a screen and the value it works.
    class ControlOnScreen
    {
        public:
            ControlOnScreen(const ParameterDescriptor& param, ui::ControlPlacement place,
                            float start)
                : value(start), place_(std::move(place)),
                  screen(
                      [this, &param](const ui::Canvas& canvas)
                      {
                          ui::face_of(place_.kind)
                              .work(canvas, {place_, param, ui::rgba(255, 255, 255), 15.0f}, value);
                      })
            {
            }

            float value; ///< Holds the value.

        private:
            /// @brief Holds the control's place.
            ui::ControlPlacement place_;

        public:
            TestSupport::InMemoryScreen screen; ///< Holds the screen the control is on.
    };

    /// @brief Returns a control of a kind in the middle of the screen, for one step.
    ui::ControlPlacement placed(ControlKind kind, float size, float step = 1.0f)
    {
        ui::ControlPlacement place{"id", kind, K_AT, size, "Word", K_AT.y + 40.0f};
        place.step = step;
        return place;
    }

    /// @brief Returns an upright lever whose first step is at the top.
    ui::ControlPlacement lever()
    {
        ui::ControlPlacement place = placed(ControlKind::Toggle, 60.0f);
        place.way = ui::StepWay::Down;
        place.legend = {"Raw", "Vintage", "Modern"};
        return place;
    }
} // namespace

TEST(Small_ControlFaces, AClickThrowsALeverOfTwoPositionsOver)
{
    ControlOnScreen control(K_BRIGHT, placed(ControlKind::Toggle, 40.0f), 0.0f);

    control.screen.click(K_AT);
    const float thrown = control.value;
    control.screen.click(K_AT);

    EXPECT_EQ(thrown, 1.0f);
    EXPECT_EQ(control.value, 0.0f);
}

TEST(Small_ControlFaces, APressBesideAPositionTakesALeverThere)
{
    ControlOnScreen control(K_MODE, lever(), 0.0f);

    control.screen.click(ui::Vec2{K_AT.x, K_AT.y + 28.0f});

    EXPECT_EQ(control.value, 2.0f);
}

TEST(Small_ControlFaces, AClickOnAPositionsWordTakesALeverThere)
{
    ControlOnScreen control(K_MODE, lever(), 0.0f);

    control.screen.click("Vintage");

    EXPECT_EQ(control.value, 1.0f);
}

TEST(Small_ControlFaces, ALeverFollowsADrag)
{
    ControlOnScreen control(K_MODE, lever(), 0.0f);

    control.screen.drag({K_AT.x, K_AT.y - 28.0f}, {K_AT.x, K_AT.y + 28.0f});

    EXPECT_EQ(control.value, 2.0f);
}

TEST(Small_ControlFaces, AWheelNotchMovesALeverOnePosition)
{
    ControlOnScreen control(K_MODE, lever(), 2.0f);

    control.screen.turn_wheel(K_AT, -1.0f);

    EXPECT_EQ(control.value, 1.0f);
}

TEST(Small_ControlFaces, AButtonOfAStepPutsTheSwitchOnIt)
{
    ControlOnScreen control(K_MODE, placed(ControlKind::Button, 30.0f, 2.0f), 0.0f);

    control.screen.click(K_AT);

    EXPECT_EQ(control.value, 2.0f);
}

TEST(Small_ControlFaces, AButtonOfTwoPositionsSpringsOutWhenPressedAgain)
{
    ControlOnScreen control(K_CHANNEL, placed(ControlKind::Button, 30.0f), 1.0f);

    control.screen.click(K_AT);

    EXPECT_EQ(control.value, 0.0f);
}

TEST(Small_ControlFaces, AJackKeepsTheCableThatIsInIt)
{
    ControlOnScreen control(K_CHANNEL, placed(ControlKind::Jack, 15.0f), 1.0f);

    control.screen.click(K_AT);

    EXPECT_EQ(control.value, 1.0f);
}

TEST(Small_ControlFaces, ALampCallsItsChannelUp)
{
    ControlOnScreen control(K_CHANNEL, placed(ControlKind::Lamp, 12.0f, 0.0f), 1.0f);

    control.screen.click(K_AT);

    EXPECT_EQ(control.value, 0.0f);
}

TEST(Small_ControlFaces, APullCollarIsPulledOutAndPushedIn)
{
    ControlOnScreen control(K_CHANNEL, placed(ControlKind::Pull, 18.0f), 0.0f);

    control.screen.click("Word");
    const float pulled = control.value;
    control.screen.click("Word");

    EXPECT_EQ(pulled, 1.0f);
    EXPECT_EQ(control.value, 0.0f);
}

TEST(Small_ControlFaces, AControlUnderThePointerNamesItsValue)
{
    ControlOnScreen control(K_MODE, lever(), 1.0f);

    control.screen.point(K_AT);
    control.screen.show();

    EXPECT_TRUE(control.screen.shows("Mode  Vintage"));
}
