/**************************************************************************/
/* test_cabinet_stage.cpp                                                 */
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
 * @file test_cabinet_stage.cpp
 * @brief Checks that a cabinet is turned and its speakers are picked by hand.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/cabinet_stage.hpp"
#include "ui/panel_library.hpp"

namespace
{
    constexpr ui::Rect K_VIEW{0.0f, 0.0f, 900.0f, 600.0f};

    /// @brief Points at the floor beside the cabinet.
    constexpr ui::Vec2 K_BESIDE{40.0f, 300.0f};

    /// @brief Holds the view of a 1x12 and the last speaker picked in it.
    class Small_CabinetStage : public ::testing::Test
    {
        protected:
            SushiDSP::CabinetDesign design_ =
                SushiDSP::computed_cabinet(SushiDSP::CabinetLayout::OneByTwelve);
            std::vector<std::size_t> missing_;
            ui::CabinetStage stage_;
            std::optional<std::size_t> picked_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    const std::optional<std::size_t> picked = stage_.draw(
                        canvas, K_VIEW, {design_, ui::panel_table().front().skin, missing_});
                    picked_ = picked.has_value() ? picked : picked_;
                }};
    };
} // namespace

TEST_F(Small_CabinetStage, AClickOnASpeakerPicksIt)
{
    screen_.click("Lakeshore 50");

    EXPECT_EQ(picked_, std::size_t{0});
}

TEST_F(Small_CabinetStage, AClickBesideTheCabinetPicksNothing)
{
    screen_.click(K_BESIDE);

    EXPECT_FALSE(picked_.has_value());
}

TEST_F(Small_CabinetStage, ADragTurnsTheFrontAwayAndPicksNothing)
{
    const ui::Vec2 speaker = screen_.place_of("Lakeshore 50");

    // Half a turn at 0.008 radians a pixel.
    screen_.drag(speaker, {speaker.x + 392.0f, speaker.y});
    screen_.show();

    EXPECT_FALSE(screen_.shows("Lakeshore 50"));
    EXPECT_FALSE(picked_.has_value());
}

TEST_F(Small_CabinetStage, TheBackHidesTheSpeakersAndTheFrontShowsThemAgain)
{
    screen_.click("Back");
    const bool hidden = !screen_.shows("Lakeshore 50");

    screen_.click("Front");

    EXPECT_TRUE(hidden);
    EXPECT_TRUE(screen_.shows("Lakeshore 50"));
}

TEST_F(Small_CabinetStage, TheClothCoversTheNamesButNotAMissingFile)
{
    screen_.click("Cloth");
    const bool covered = !screen_.shows("Lakeshore 50");

    missing_ = {0};
    screen_.show();

    EXPECT_TRUE(covered);
    EXPECT_TRUE(screen_.shows("not there"));
}
