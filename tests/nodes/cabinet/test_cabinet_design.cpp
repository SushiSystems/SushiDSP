/**************************************************************************/
/* test_cabinet_design.cpp                                                */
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
 * @file test_cabinet_design.cpp
 * @brief Tests the limits and the comparison of a cabinet's recipe.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

TEST(Small_CabinetDesign, CabinetOfAFileHoldsOneResponseAtRest)
{
    SushiDSP::CabinetResponse expected;
    expected.file = "one.wav";

    const SushiDSP::CabinetDesign design = SushiDSP::cabinet_of("one.wav");

    ASSERT_EQ(design.responses.size(), 1u);
    EXPECT_TRUE(design.responses[0] == expected);
}

TEST(Small_CabinetDesign, WithinLimitsHoldsEverySettingInItsRange)
{
    SushiDSP::CabinetDesign design = SushiDSP::cabinet_of("one.wav");
    design.responses[0].delay_ms = -1.0f;
    design.responses[0].length_ms = 1000.0f;
    design.responses[0].low_cut_hz = 5.0f;
    design.high_cut_hz = -3.0f;

    const SushiDSP::CabinetDesign held = SushiDSP::within_limits(design);

    EXPECT_EQ(held.responses[0].delay_ms, 0.0f);
    EXPECT_EQ(held.responses[0].length_ms, SushiDSP::CabinetResponse::K_LONGEST_MS);
    EXPECT_EQ(held.responses[0].low_cut_hz, 20.0f);
    EXPECT_EQ(held.high_cut_hz, 0.0f);
}

TEST(Small_CabinetDesign, WithinLimitsKeepsTheFirstEightResponses)
{
    SushiDSP::CabinetDesign design;
    design.responses.resize(12);
    design.responses[7].name = "eighth";

    const SushiDSP::CabinetDesign held = SushiDSP::within_limits(design);

    ASSERT_EQ(held.responses.size(), SushiDSP::CabinetDesign::K_MOST_RESPONSES);
    EXPECT_EQ(held.responses.back().name, "eighth");
}

TEST(Small_CabinetDesign, ComparisonSeesOneSetting)
{
    const SushiDSP::CabinetDesign design = SushiDSP::cabinet_of("one.wav");
    SushiDSP::CabinetDesign changed = design;
    changed.responses[0].fade_ms = 6.0f;

    EXPECT_FALSE(changed == design);
}

TEST(Small_CabinetDesign, AResponseWithAMicrophoneAndNoFileIsComputed)
{
    EXPECT_TRUE(SushiDSP::computed_response({}).is_computed());
}

TEST(Small_CabinetDesign, AFileTakesThePlaceOfAComputedResponse)
{
    SushiDSP::CabinetResponse response = SushiDSP::computed_response({});

    response.file = "one.wav";

    EXPECT_FALSE(response.is_computed());
}

TEST(Small_CabinetDesign, WithinLimitsTakesTheMicrophonesOutOfACabinetWithoutABox)
{
    SushiDSP::CabinetDesign design = SushiDSP::cabinet_of("one.wav");
    design.responses[0].microphone = SushiDSP::ComputedMicrophone{};

    EXPECT_FALSE(SushiDSP::within_limits(design).responses[0].microphone.has_value());
}

TEST(Small_CabinetDesign, AComputedCabinetHasTheBoxOfItsLayout)
{
    const SushiDSP::CabinetDesign design =
        SushiDSP::computed_cabinet(SushiDSP::CabinetLayout::TwoByTwelve);

    ASSERT_TRUE(design.build.has_value());
    EXPECT_EQ(*design.build, SushiDSP::build_of(SushiDSP::CabinetLayout::TwoByTwelve));
}
