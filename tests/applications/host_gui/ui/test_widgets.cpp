/**************************************************************************/
/* test_widgets.cpp                                                       */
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
 * @file test_widgets.cpp
 * @brief Checks what a click, a drag and the wheel do to the controls.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/knob_math.hpp"
#include "ui/widgets.hpp"

namespace
{
    using SushiDSP::ParameterDescriptor;
    using SushiDSP::ParamKind;
    using TestSupport::InMemoryScreen;

    constexpr ui::Vec2 K_AT{200.0f, 200.0f};
    constexpr ui::Rect K_BOX{100.0f, 100.0f, 200.0f, 200.0f};
    constexpr const char* K_MODES[] = {"Digital", "Analog", "Tape"};

    constexpr ParameterDescriptor K_DRIVE = {"drive", "Drive",           0.0f, 1.0f,
                                             0.5f,    ParamKind::Linear, ""};
    constexpr ParameterDescriptor K_LEVEL = {
        "level", "Level", -24.0f, 24.0f, 0.0f, ParamKind::Decibel, "dB"};
    constexpr ParameterDescriptor K_MODE = {"mode", "Mode", 0.0f, 2.0f, 0.0f, ParamKind::Choice,
                                            "",     K_MODES};

    /// @brief Holds one knob in the middle of a screen and the value it turns.
    class KnobOnScreen
    {
        public:
            explicit KnobOnScreen(const ParameterDescriptor& param, float start)
                : value(start), screen(
                                    [this, &param](const ui::Canvas& canvas)
                                    {
                                        ui::knob(canvas, "knob", K_AT, 40.0f, ui::panel_knob_skin(),
                                                 param, value);
                                    })
            {
            }

            float value;           ///< Holds the value.
            InMemoryScreen screen; ///< Holds the screen the knob is on.
    };
} // namespace

TEST(Small_Widgets, AKnobDraggedUpRaisesItsValue)
{
    KnobOnScreen knob(K_DRIVE, 0.5f);

    knob.screen.drag(K_AT, {K_AT.x, K_AT.y - 40.0f});

    EXPECT_GT(knob.value, 0.5f);
}

TEST(Small_Widgets, AWheelTurnedTowardsTheHandLowersAKnob)
{
    KnobOnScreen knob(K_DRIVE, 0.5f);

    knob.screen.turn_wheel(K_AT, -1.0f);

    EXPECT_LT(knob.value, 0.5f);
}

TEST(Small_Widgets, ADoubleClickPutsAKnobBackToItsDefault)
{
    KnobOnScreen knob(K_DRIVE, 0.9f);

    knob.screen.double_click(K_AT);

    EXPECT_EQ(knob.value, K_DRIVE.default_value);
}

TEST(Small_Widgets, ADragOfOneStepsTravelMovesAChoiceOneStep)
{
    KnobOnScreen knob(K_MODE, 0.0f);

    knob.screen.drag(K_AT, {K_AT.x, K_AT.y - ui::step_travel(K_MODE, false)});

    EXPECT_EQ(knob.value, 1.0f);
}

TEST(Small_Widgets, TheFramesOfASlowDragAddUpToAChoicesStep)
{
    // Each of the drag's two frames goes less than half a step.
    KnobOnScreen knob(K_MODE, 0.0f);

    knob.screen.drag(K_AT, {K_AT.x, K_AT.y - 0.8f * ui::step_travel(K_MODE, false)});

    EXPECT_EQ(knob.value, 1.0f);
}

TEST(Small_Widgets, ADragPastTheLastChoiceStaysOnIt)
{
    KnobOnScreen knob(K_MODE, 1.0f);

    knob.screen.drag(K_AT, {K_AT.x, K_AT.y - 150.0f});

    EXPECT_EQ(knob.value, K_MODE.max);
}

TEST(Small_Widgets, AClickLeavesAChoiceWhereItStands)
{
    KnobOnScreen knob(K_MODE, 1.0f);

    knob.screen.click(K_AT);

    EXPECT_EQ(knob.value, 1.0f);
}

TEST(Small_Widgets, AWheelNotchMovesAChoiceOneStep)
{
    KnobOnScreen knob(K_MODE, 0.0f);

    knob.screen.turn_wheel(K_AT, 1.0f);

    EXPECT_EQ(knob.value, 1.0f);
}

TEST(Small_Widgets, ADoubleClickPutsAChoiceBackToItsDefault)
{
    KnobOnScreen knob(K_MODE, 2.0f);

    knob.screen.double_click(K_AT);

    EXPECT_EQ(knob.value, K_MODE.default_value);
}

TEST(Small_Widgets, AKnobUnderThePointerNamesItsValue)
{
    KnobOnScreen knob(K_MODE, 2.0f);

    knob.screen.point(K_AT);
    knob.screen.show();

    EXPECT_TRUE(knob.screen.shows("Mode  Tape"));
}

TEST(Small_Widgets, AFadersCapFollowsThePointerOneToOne)
{
    float value = 0.0f;
    static constexpr ui::Rect K_WAY{180.0f, 100.0f, 34.0f, 300.0f};
    InMemoryScreen screen(
        [&value](const ui::Canvas& canvas)
        {
            ui::fader(canvas, "fader", K_WAY, 0u, 0u, K_LEVEL, value);
        });
    const float middle = ui::fader_y(K_WAY, 0.5f);

    screen.drag({197.0f, middle}, {197.0f, middle - 60.0f});

    EXPECT_NEAR(ui::fader_y(K_WAY, (value - K_LEVEL.min) / (K_LEVEL.max - K_LEVEL.min)),
                middle - 60.0f, 0.5f);
}

TEST(Small_Widgets, ASliderDraggedToTheRightRaisesItsValue)
{
    float value = 0.0f;
    InMemoryScreen screen(
        [&value](const ui::Canvas& canvas)
        {
            ui::slider(canvas, "slider", K_BOX, false, K_LEVEL, value);
        });

    screen.drag(K_AT, {K_AT.x + 30.0f, K_AT.y});

    EXPECT_GT(value, 0.0f);
}

TEST(Small_Widgets, ATextButtonReportsOneClickOnce)
{
    int clicks = 0;
    InMemoryScreen screen(
        [&clicks](const ui::Canvas& canvas)
        {
            clicks += ui::text_button(canvas, "id", K_BOX, "Press", std::nullopt, "") ? 1 : 0;
        });

    screen.click("Press");

    EXPECT_EQ(clicks, 1);
}

TEST(Small_Widgets, TheRightButtonAsksForAMenuAndIsNoClick)
{
    int clicks = 0;
    int menus = 0;
    InMemoryScreen screen(
        [&clicks, &menus](const ui::Canvas& canvas)
        {
            const ui::Press press = ui::press_area(canvas, "id", K_BOX);
            clicks += press.clicked ? 1 : 0;
            menus += press.menu ? 1 : 0;
        });

    screen.click(K_AT, ImGuiMouseButton_Right);

    EXPECT_EQ(clicks, 0);
    EXPECT_EQ(menus, 1);
}

TEST(Small_Widgets, AButtonsHelpIsShownOnceThePointerRests)
{
    InMemoryScreen screen(
        [](const ui::Canvas& canvas)
        {
            ui::icon_button(canvas, "id", K_BOX, ui::Icon::Play, false, "Play the tape");
        });
    screen.point(K_AT);
    const bool at_once = screen.shows("Play the tape");

    screen.wait(1.0f);
    screen.show();

    EXPECT_FALSE(at_once);
    EXPECT_TRUE(screen.shows("Play the tape"));
}

TEST(Small_Widgets, TheUpperStepGoesBackAndTheLowerGoesOn)
{
    int position = 0;
    InMemoryScreen screen(
        [&position](const ui::Canvas& canvas)
        {
            position += ui::step_buttons(canvas, "id", K_BOX, "");
        });

    screen.click(ui::Vec2{K_AT.x, 150.0f});
    const int after_upper = position;
    screen.click(ui::Vec2{K_AT.x, 250.0f});

    EXPECT_EQ(after_upper, -1);
    EXPECT_EQ(position, 0);
}

TEST(Small_Widgets, AChoiceIsNamedByItsWord)
{
    EXPECT_EQ(ui::value_text(K_MODE, 1.0f), "Analog");
}

TEST(Small_Widgets, AChoiceWithoutWordsIsCountedFromOne)
{
    ParameterDescriptor bare = K_MODE;
    bare.choice_names = nullptr;

    EXPECT_EQ(ui::value_text(bare, 1.0f), "2");
}

TEST(Small_Widgets, ALevelCarriesItsSignAndItsUnit)
{
    EXPECT_EQ(ui::value_text(K_LEVEL, 3.0f), "+3.0 dB");
}

TEST(Small_Widgets, APlainControlReadsFromZeroToTen)
{
    EXPECT_EQ(ui::value_text(K_DRIVE, 0.75f), "7.5");
}
