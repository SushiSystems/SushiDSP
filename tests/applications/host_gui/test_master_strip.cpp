/**************************************************************************/
/* test_master_strip.cpp                                                  */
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
 * @file test_master_strip.cpp
 * @brief Tests what MasterStrip makes of the mix.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>

#include "master_strip.hpp"

namespace
{
    constexpr std::uint32_t K_BLOCK = 256;
    constexpr double K_RATE = 48000.0;
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Holds a strip and runs a tone of 750 Hz, 64 frames a period, through it.
    class Small_MasterStrip : public ::testing::Test
    {
        protected:
            Small_MasterStrip() : strip_({K_RATE, K_BLOCK, 2})
            {
            }

            /// @brief Runs so many blocks of a tone through the strip, both sides alike.
            /// @return The highest sample of the last block.
            float run(float level, int blocks, bool rolling = false)
            {
                float highest = 0.0f;
                for (int block = 0; block < blocks; ++block)
                {
                    left_.assign(K_BLOCK, 0.0f);
                    for (std::uint32_t frame = 0; frame < K_BLOCK; ++frame)
                    {
                        left_[frame] =
                            level * static_cast<float>(std::sin(2.0 * K_PI * frame / 64.0));
                    }
                    right_ = left_;
                    float* const mix[2] = {left_.data(), right_.data()};
                    strip_.process(mix, K_BLOCK, rolling);
                    highest = *std::max_element(left_.begin(), left_.end());
                }
                return highest;
            }

            MasterStrip strip_;
            std::vector<float> left_;
            std::vector<float> right_;
    };
} // namespace

TEST_F(Small_MasterStrip, AStripAtRestLeavesAQuietMixAlone)
{
    EXPECT_EQ(run(0.25f, 4), 0.25f);
}

TEST_F(Small_MasterStrip, TheFaderScalesTheMix)
{
    MasterSettings settings = strip_.settings();
    settings.level_db = -20.0f;
    strip_.set_settings(settings);

    EXPECT_NEAR(run(0.5f, 4), 0.05f, 1.0e-6f);
}

TEST_F(Small_MasterStrip, TheCeilingHoldsALoudMix)
{
    MasterSettings settings = strip_.settings();
    settings.ceiling_db = -6.0f;
    strip_.set_settings(settings);

    // The top of the wave falls on a sample, so the sample peak is the true peak.
    EXPECT_LT(run(1.0f, 20), std::pow(10.0f, -5.9f / 20.0f));
    EXPECT_NEAR(strip_.take_ceiling_reduction_db(), 6.0f, 0.1f);
}

TEST_F(Small_MasterStrip, ACeilingSwitchedOutLetsALoudMixPassWithoutDelay)
{
    MasterSettings settings = strip_.settings();
    settings.ceiling_on = false;
    strip_.set_settings(settings);

    EXPECT_EQ(run(1.0f, 4), 1.0f);
    EXPECT_EQ(strip_.latency_frames(), 0u);
}

TEST_F(Small_MasterStrip, AUnitFollowsItsControlsOnceItIsSwitchedIn)
{
    MasterSettings settings = strip_.settings();
    settings.equalizer.is_on = true;
    strip_.set_settings(settings);
    const float at_rest = run(0.1f, 40);

    // The Program EQ's last control is its output level.
    settings.equalizer.values.back() = -6.0f;
    strip_.set_settings(settings);

    EXPECT_NEAR(run(0.1f, 40) / at_rest, std::pow(10.0f, -6.0f / 20.0f), 0.01f);
}

TEST_F(Small_MasterStrip, BothSidesRunThroughTheUnitsAlike)
{
    MasterSettings settings = strip_.settings();
    settings.equalizer.is_on = true;
    settings.limiter.is_on = true;
    strip_.set_settings(settings);

    run(0.5f, 10);

    EXPECT_EQ(left_, right_);
}

TEST_F(Small_MasterStrip, TheSongIsMeasuredFromWhereTheTapeStarts)
{
    run(0.5f, 8, true);
    run(0.5f, 1, false);

    run(0.05f, 8, true);

    EXPECT_NEAR(strip_.loudness().true_peak, 20.0f * std::log10(0.05f), 0.2f);
}

TEST_F(Small_MasterStrip, ProcessPerformsNoHeapAllocation)
{
    MasterSettings settings = strip_.settings();
    settings.equalizer.is_on = true;
    settings.limiter.is_on = true;
    strip_.set_settings(settings);
    left_.assign(K_BLOCK, 0.5f);
    right_ = left_;
    float* const mix[2] = {left_.data(), right_.data()};
    SushiDSP::test::AllocationTrap trap;

    trap.arm();
    strip_.process(mix, K_BLOCK, true);
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}

TEST(Small_StageSwitch, AStageSwitchedInFadesOverItsSteps)
{
    StageSwitch stage;
    stage.runs();
    stage.set(true);
    std::vector<float> mix(6, 0.0f);
    const std::vector<float> made(6, 1.0f);
    float* const mixes[1] = {mix.data()};
    const float* const stages[1] = {made.data()};

    stage.blend(mixes, stages, 1, 6, 0.25f);

    EXPECT_EQ(mix, (std::vector<float>{0.25f, 0.5f, 0.75f, 1.0f, 1.0f, 1.0f}));
}

TEST(Small_StageSwitch, AStageNeedNotRunOnceItFadedOut)
{
    StageSwitch stage;
    stage.set(true);
    stage.runs();
    stage.set(false);
    std::vector<float> mix(6, 0.0f);
    float* const mixes[1] = {mix.data()};
    const float* const stages[1] = {mix.data()};
    EXPECT_TRUE(stage.runs());

    stage.blend(mixes, stages, 1, 6, 0.25f);

    EXPECT_FALSE(stage.runs());
}
