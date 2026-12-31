/**************************************************************************/
/* test_response_row.cpp                                                  */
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
 * @file test_response_row.cpp
 * @brief Tests the controls of one response of a cabinet and of the whole.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/response_row.hpp"

namespace
{
    constexpr float K_WIDTH = 1130.0f;

    /// @brief The middle of the level's knob: the first of seven between 366 and 1086.
    constexpr ui::Vec2 K_LEVEL{417.0f, 17.0f};

    /// @brief The middle of the low cut's knob, the sixth of them.
    constexpr ui::Vec2 K_LOW_CUT{932.0f, 17.0f};

    /// @brief Holds the row of a response at rest.
    class Small_ResponseRow : public ::testing::Test
    {
        protected:
            Small_ResponseRow()
            {
                response_.file = "memory/edge.wav";
                screen_.show();
            }

            /// @brief Makes the row that of a computed response.
            void compute()
            {
                response_ = SushiDSP::computed_response({});
                screen_.show();
            }

            bool missing_ = false;
            bool changed_ = false;
            ui::ResponseAction asked_ = ui::ResponseAction::None;
            SushiDSP::CabinetResponse response_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    const ui::RowEdit edit =
                        ui::draw_response_row(canvas, K_WIDTH, 0, missing_, 2, response_);
                    changed_ = changed_ || edit.changed;
                    asked_ = edit.action == ui::ResponseAction::None ? asked_ : edit.action;
                }};
    };

    /// @brief Holds the row of the whole cabinet.
    class Small_WholeRow : public ::testing::Test
    {
        protected:
            SushiDSP::CabinetDesign design_;
            bool changed_ = false;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    changed_ = ui::draw_whole_row(canvas, K_WIDTH, design_) || changed_;
                }};
    };
} // namespace

TEST_F(Small_ResponseRow, DrawingItChangesNothing)
{
    EXPECT_FALSE(changed_);
    EXPECT_EQ(asked_, ui::ResponseAction::None);
}

TEST_F(Small_ResponseRow, TheLevelsKnobTurnsTheLevel)
{
    screen_.drag(K_LEVEL, {K_LEVEL.x, K_LEVEL.y + 30.0f});

    EXPECT_TRUE(changed_);
    EXPECT_LT(response_.level_db, 0.0f);
}

TEST_F(Small_ResponseRow, ACutIsOffUntilItsKnobIsTurned)
{
    EXPECT_EQ(response_.low_cut_hz, 0.0f);

    screen_.drag(K_LOW_CUT, {K_LOW_CUT.x, K_LOW_CUT.y - 30.0f});

    EXPECT_GT(response_.low_cut_hz, 20.0f);
}

TEST_F(Small_ResponseRow, AClickOnAMissingFileAsksForAnother)
{
    missing_ = true;
    screen_.show();

    screen_.click("The file is not there");

    EXPECT_EQ(asked_, ui::ResponseAction::Replace);
}

TEST_F(Small_WholeRow, ItsLastKnobIsTheLevelOfTheCabinet)
{
    const ui::Vec2 level{K_WIDTH - 38.0f, 24.0f};

    screen_.drag(level, {level.x, level.y + 30.0f});

    EXPECT_TRUE(changed_);
    EXPECT_LT(design_.level_db, 0.0f);
}

TEST_F(Small_ResponseRow, AComputedResponseSaysWhereItIsHeard)
{
    compute();

    EXPECT_TRUE(screen_.shows("Cone 1, 50 mm in front"));
}

TEST_F(Small_ResponseRow, ADistanceUnderZeroPutsAComputedMicrophoneBehindTheCabinet)
{
    compute();
    screen_.click("Cone 1, 50 mm in front");
    // The slider reaches as far to either side, so its value stands at zero.
    const ui::Vec2 zero = screen_.place_of("50 mm");

    screen_.click(ui::Vec2{zero.x - 40.0f, zero.y});

    EXPECT_TRUE(changed_);
    EXPECT_TRUE(response_.microphone->behind);
    EXPECT_GT(response_.microphone->distance_mm, 0.0f);
}

TEST_F(Small_ResponseRow, AComputedResponseCanPlayAFileInstead)
{
    compute();
    screen_.click("Cone 1, 50 mm in front");

    screen_.click("Play a file instead...");

    EXPECT_EQ(asked_, ui::ResponseAction::Replace);
}

TEST_F(Small_ResponseRow, AFileInAComputedResponsesPlaceIsTakenOutAgain)
{
    response_.microphone = SushiDSP::ComputedMicrophone{};
    screen_.show();
    screen_.click("edge.wav");

    screen_.click("Back to the computed response");

    EXPECT_TRUE(response_.is_computed());
}
