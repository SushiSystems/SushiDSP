/**************************************************************************/
/* test_gain_ramp.cpp                                                     */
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
 * @file test_gain_ramp.cpp
 * @brief Checks the level that slides to a new gain over one block.
 * @author Mustafa Garip & Sushi Systems
 */

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "gain_ramp.hpp"

namespace
{
    constexpr std::uint32_t K_FRAMES = 4;

    using Block = std::array<float, K_FRAMES>;

    constexpr Block K_ONES = {1.0f, 1.0f, 1.0f, 1.0f};

    /// @brief Runs one channel of ones through a ramp.
    Block ones_through(GainRamp& ramp)
    {
        Block block = K_ONES;
        float* channels[] = {block.data()};
        ramp.apply(channels, 1, K_FRAMES);
        return block;
    }
} // namespace

TEST(Small_GainRamp, ANewRampPassesTheBlockUntouched)
{
    GainRamp ramp;
    EXPECT_EQ(ones_through(ramp), K_ONES);
}

TEST(Small_GainRamp, ANewGainIsReachedInEqualStepsAtTheEndOfTheBlock)
{
    GainRamp ramp;
    ramp.set(0.5f);
    // Every step is an eighth, which a float holds exactly.
    EXPECT_EQ(ones_through(ramp), (Block{0.875f, 0.75f, 0.625f, 0.5f}));
}

TEST(Small_GainRamp, AReachedGainHoldsOverTheNextBlock)
{
    GainRamp ramp;
    ramp.set(0.5f);
    ones_through(ramp);
    EXPECT_EQ(ones_through(ramp), (Block{0.5f, 0.5f, 0.5f, 0.5f}));
}

TEST(Small_GainRamp, EveryChannelTakesTheSameSlide)
{
    GainRamp ramp;
    ramp.set(0.0f);
    Block left = K_ONES;
    Block right = K_ONES;
    float* channels[] = {left.data(), right.data()};
    ramp.apply(channels, 2, K_FRAMES);
    EXPECT_EQ(left, right);
}

TEST(Small_GainRamp, AJumpTakesTheNewGainWithoutASlide)
{
    GainRamp ramp;
    ramp.set(0.5f);

    ramp.jump();

    EXPECT_EQ(ones_through(ramp), (Block{0.5f, 0.5f, 0.5f, 0.5f}));
}
