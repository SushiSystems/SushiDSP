/**************************************************************************/
/* test_roll_log.cpp                                                      */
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
 * @file test_roll_log.cpp
 * @brief Tests how RollLog notes where the tape stood.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/nodes/capture/roll_log.hpp>
#include <SushiDSP/nodes/capture/transport.hpp>

namespace
{
    constexpr std::uint32_t K_BLOCK = 256;

    /// @brief Notes one block and moves the tape over it.
    void roll(SushiDSP::RollLog& log, SushiDSP::Transport& transport, std::uint64_t stream_frame)
    {
        log.note(stream_frame, transport, K_BLOCK);
        transport.advance(K_BLOCK);
    }

    /// @brief Holds a log and a tape that plays from frame 1000.
    class Small_RollLog : public ::testing::Test
    {
        protected:
            Small_RollLog()
            {
                transport_.seek(1000);
                transport_.play();
            }

            SushiDSP::RollLog log_;
            SushiDSP::Transport transport_;
    };
} // namespace

TEST_F(Small_RollLog, RollLogJoinsTheBlocksTheTapeRolledOnThrough)
{
    roll(log_, transport_, 0);
    roll(log_, transport_, K_BLOCK);

    const std::vector<SushiDSP::RolledRun> runs = log_.runs();

    ASSERT_EQ(runs.size(), 1u);
    EXPECT_EQ(runs[0].stream_frame, 0u);
    EXPECT_EQ(runs[0].timeline_frame, 1000u);
    EXPECT_EQ(runs[0].frames, 2u * K_BLOCK);
}

TEST_F(Small_RollLog, RollLogBeginsARunWhereTheLoopTurns)
{
    transport_.set_loop(1000, 1100);

    roll(log_, transport_, 0);

    const std::vector<SushiDSP::RolledRun> runs = log_.runs();
    ASSERT_EQ(runs.size(), 3u);
    EXPECT_EQ(runs[1].stream_frame, 100u);
    EXPECT_EQ(runs[1].timeline_frame, 1000u);
    EXPECT_EQ(runs[2].frames, 56u);
}

TEST_F(Small_RollLog, RollLogBeginsARunAfterASeek)
{
    roll(log_, transport_, 0);
    transport_.seek(9000);

    roll(log_, transport_, K_BLOCK);

    const std::vector<SushiDSP::RolledRun> runs = log_.runs();
    ASSERT_EQ(runs.size(), 2u);
    EXPECT_EQ(runs[1].stream_frame, K_BLOCK);
    EXPECT_EQ(runs[1].timeline_frame, 9000u);
}

TEST_F(Small_RollLog, RollLogBeginsARunAfterABlockThatNeverReachedTheStream)
{
    roll(log_, transport_, 0);
    transport_.advance(K_BLOCK);

    roll(log_, transport_, K_BLOCK);

    const std::vector<SushiDSP::RolledRun> runs = log_.runs();
    ASSERT_EQ(runs.size(), 2u);
    EXPECT_EQ(runs[1].stream_frame, K_BLOCK);
    EXPECT_EQ(runs[1].timeline_frame, 1000u + 2u * K_BLOCK);
}

TEST_F(Small_RollLog, RollLogForgetsItsRunsWhenItIsCleared)
{
    roll(log_, transport_, 0);

    log_.clear();

    EXPECT_TRUE(log_.runs().empty());
}

TEST_F(Small_RollLog, RollLogKeepsTheNewestRunsWhenItIsFull)
{
    const std::uint64_t count = SushiDSP::RollLog::K_CAPACITY + 10;
    for (std::uint64_t index = 0; index < count; ++index)
    {
        transport_.seek(index * 10000);
        log_.note(index * K_BLOCK, transport_, K_BLOCK);
    }

    EXPECT_EQ(log_.runs().back().timeline_frame, (count - 1) * 10000);
}

TEST_F(Small_RollLog, NotePerformsNoHeapAllocation)
{
    transport_.set_loop(1000, 1100);
    SushiDSP::test::AllocationTrap trap;

    trap.arm();
    roll(log_, transport_, 0);
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
