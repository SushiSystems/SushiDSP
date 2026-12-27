/**************************************************************************/
/* test_response_conditioning.cpp                                         */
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
 * @file test_response_conditioning.cpp
 * @brief Tests the fade and the level of an impulse response.
 * @author Mustafa Garip
 */

#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/io/response_conditioning.hpp>

TEST(Small_ResponseConditioning, FadeOutFollowsHalfACosine)
{
    std::vector<float> samples(6, 1.0f);

    SushiDSP::fade_out(samples, 4);

    const std::vector<float> expected{1.0f, 1.0f, 1.0f, 0.853553391f, 0.5f, 0.146446609f};
    ASSERT_EQ(samples.size(), expected.size());
    EXPECT_FLOAT_EQ(samples[2], expected[2]);
    EXPECT_FLOAT_EQ(samples[3], expected[3]);
    EXPECT_FLOAT_EQ(samples[4], expected[4]);
    EXPECT_FLOAT_EQ(samples[5], expected[5]);
}

TEST(Small_ResponseConditioning, FadeOutLongerThanTheResponseTakesAllOfIt)
{
    std::vector<float> samples(2, 1.0f);

    SushiDSP::fade_out(samples, 100);

    EXPECT_FLOAT_EQ(samples[0], 1.0f);
    EXPECT_FLOAT_EQ(samples[1], 0.5f);
}

TEST(Small_ResponseConditioning, BandLevelGainUndoesTheLevelOfAnImpulse)
{
    EXPECT_NEAR(SushiDSP::band_level_gain({0.25f}, 48000.0, 0.0f, 20000.0f), 4.0, 1e-6);
}

TEST(Small_ResponseConditioning, BandLevelGainOfNothingIsOne)
{
    EXPECT_EQ(SushiDSP::band_level_gain({}, 48000.0, 100.0f, 5000.0f), 1.0);
}
