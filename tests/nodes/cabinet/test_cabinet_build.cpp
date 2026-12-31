/**************************************************************************/
/* test_cabinet_build.cpp                                                 */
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
 * @file test_cabinet_build.cpp
 * @brief Tests the layouts, the limits and the places of a cabinet's build.
 * @author Mustafa Garip
 */

#include <cmath>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_build.hpp>

using SushiDSP::CabinetBuild;
using SushiDSP::CabinetLayout;

TEST(Small_CabinetBuild, TheFirstSpeakerOfAFourByTwelveStandsAcrossTheMiddleFromTheLast)
{
    const CabinetBuild build = SushiDSP::build_of(CabinetLayout::FourByTwelve);

    const SushiDSP::SpeakerPlace first = SushiDSP::speaker_place(build, 0);
    const SushiDSP::SpeakerPlace last = SushiDSP::speaker_place(build, 3);

    EXPECT_NE(first.left_m, 0.0);
    EXPECT_NE(first.up_m, 0.0);
    EXPECT_EQ(first.left_m, -last.left_m);
    EXPECT_EQ(first.up_m, -last.up_m);
}

TEST(Small_CabinetBuild, WithinLimitsHoldsEveryMeasureInItsRange)
{
    CabinetBuild build = SushiDSP::build_of(CabinetLayout::OneByTwelve);
    build.depth_m = 9.0f;
    build.back_opening = -1.0f;
    build.lining = 2.0f;
    build.power_watts = 1.0e6f;

    const CabinetBuild held = SushiDSP::within_limits(build);

    EXPECT_EQ(held.depth_m, CabinetBuild::K_DEEPEST_M);
    EXPECT_EQ(held.back_opening, 0.0f);
    EXPECT_EQ(held.lining, 1.0f);
    EXPECT_EQ(held.power_watts, CabinetBuild::K_MOST_WATTS);
}

TEST(Small_CabinetBuild, WithinLimitsKeepsTheBoxAsWideAsItsSpeakers)
{
    CabinetBuild build = SushiDSP::build_of(CabinetLayout::TwoByTwelve);
    build.width_m = CabinetBuild::K_SMALLEST_M;

    // Two 12 inch speakers side by side need twice 12 inches.
    EXPECT_GE(SushiDSP::within_limits(build).width_m, 2.0f * 12.0f * 0.0254f);
}

TEST(Small_CabinetBuild, WithinLimitsFillsEveryPlaceWithTheFirstSpeaker)
{
    CabinetBuild build = SushiDSP::build_of(CabinetLayout::TwoByTwelve);
    build.speakers = {{"moss50", "", ""}};

    const CabinetBuild held = SushiDSP::within_limits(build);

    ASSERT_EQ(held.speakers.size(), 2u);
    EXPECT_EQ(held.speakers[1].model, "moss50");
}

TEST(Small_CabinetBuild, AnotherLayoutKeepsTheBackAndTheSpeakers)
{
    CabinetBuild build = SushiDSP::build_of(CabinetLayout::FourByTwelve);
    build.back_opening = 0.5f;
    build.speakers[0].model = "moss50";

    const CabinetBuild changed = SushiDSP::with_layout(build, CabinetLayout::OneByTwelve);

    EXPECT_EQ(changed.width_m, SushiDSP::build_of(CabinetLayout::OneByTwelve).width_m);
    EXPECT_EQ(changed.back_opening, 0.5f);
    ASSERT_EQ(changed.speakers.size(), 1u);
    EXPECT_EQ(changed.speakers[0].model, "moss50");
}

TEST(Small_CabinetBuild, ATwelveInchSpeakerDoesNotStayInATenInchPlace)
{
    const CabinetBuild build = SushiDSP::build_of(CabinetLayout::OneByTwelve);

    const CabinetBuild changed = SushiDSP::with_layout(build, CabinetLayout::OneByTen);

    EXPECT_EQ(changed.speakers[0].model, "lakeshore25");
}

TEST(Small_CabinetBuild, TheSpeakersStandAsFarApartAsTheBuildSays)
{
    CabinetBuild build = SushiDSP::build_of(CabinetLayout::FourByTwelve);
    build.spacing_m = 0.375f;

    const SushiDSP::SpeakerPlace first = SushiDSP::speaker_place(build, 0);
    const SushiDSP::SpeakerPlace last = SushiDSP::speaker_place(build, 3);

    EXPECT_EQ(std::fabs(first.left_m - last.left_m), 0.375);
    EXPECT_EQ(std::fabs(first.up_m - last.up_m), 0.375);
}

TEST(Small_CabinetBuild, WithinLimitsKeepsTheSpeakersInsideTheBox)
{
    CabinetBuild build = SushiDSP::build_of(CabinetLayout::FourByTwelve);
    build.width_m = 0.80f;
    build.height_m = 0.70f;
    build.spacing_m = CabinetBuild::K_WIDEST_M;

    const CabinetBuild held = SushiDSP::within_limits(build);

    // The outer edges of two 12 inch speakers lie one distance and 12 inches apart.
    EXPECT_LE(held.spacing_m + 12.0f * 0.0254f, 0.70f);
    EXPECT_GT(held.spacing_m, SushiDSP::layout_figures(CabinetLayout::FourByTwelve).spacing_m);
}

TEST(Small_CabinetBuild, WithinLimitsKeepsTheSpeakersFromOverlapping)
{
    CabinetBuild build = SushiDSP::build_of(CabinetLayout::TwoByTwelve);
    build.spacing_m = 0.1f;

    EXPECT_EQ(SushiDSP::within_limits(build).spacing_m,
              SushiDSP::layout_figures(CabinetLayout::TwoByTwelve).spacing_m);
}

TEST(Small_CabinetBuild, TheDistanceOfASingleSpeakerChangesNothing)
{
    CabinetBuild build = SushiDSP::build_of(CabinetLayout::OneByTwelve);
    build.spacing_m = 0.5f;

    EXPECT_EQ(SushiDSP::within_limits(build), SushiDSP::build_of(CabinetLayout::OneByTwelve));
}
