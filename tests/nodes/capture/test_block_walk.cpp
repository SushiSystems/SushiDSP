/**************************************************************************/
/* test_block_walk.cpp                                                    */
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
 * @file test_block_walk.cpp
 * @brief Tests how BlockWalk splits a block into the runs a transport plays.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/capture/block_walk.hpp>
#include <SushiDSP/nodes/capture/transport.hpp>

namespace
{
    /// @brief Lists the runs of a transport's next block.
    std::vector<SushiDSP::BlockRun> runs_of(const SushiDSP::Transport& transport,
                                            std::uint32_t frames)
    {
        std::vector<SushiDSP::BlockRun> runs;
        SushiDSP::BlockWalk walk(transport, frames);
        SushiDSP::BlockRun run;
        while (walk.next(run))
        {
            runs.push_back(run);
        }
        return runs;
    }

    /// @brief Lists how many output frames each run of a transport's next block covers.
    std::vector<std::uint32_t> lengths_of(const SushiDSP::Transport& transport,
                                          std::uint32_t frames)
    {
        std::vector<std::uint32_t> lengths;
        for (const SushiDSP::BlockRun& run : runs_of(transport, frames))
        {
            lengths.push_back(run.frames);
        }
        return lengths;
    }

    /// @brief Names a speed and a timeline frame, and the output frames until it is reached.
    struct FramesToRow
    {
            const char* name;
            double speed;
            std::uint64_t timeline_frame;
            std::uint32_t frames;
    };

    class Small_BlockRunFramesTo : public ::testing::TestWithParam<FramesToRow>
    {
    };
} // namespace

TEST(Small_BlockWalk, BlockWalkCoversABlockInOneRunWithoutALoop)
{
    SushiDSP::Transport transport;
    transport.seek(1000);

    const std::vector<SushiDSP::BlockRun> runs = runs_of(transport, 256);

    ASSERT_EQ(runs.size(), 1u);
    EXPECT_EQ(runs[0].offset, 0u);
    EXPECT_EQ(runs[0].frames, 256u);
    EXPECT_EQ(runs[0].position, 1000u);
    EXPECT_EQ(runs[0].distance, 256u);
}

TEST(Small_BlockWalk, BlockWalkBeginsASecondRunWhereTheLoopTurns)
{
    SushiDSP::Transport transport;
    transport.set_loop(1000, 1100);
    transport.seek(1050);

    const std::vector<SushiDSP::BlockRun> runs = runs_of(transport, 128);

    ASSERT_EQ(runs.size(), 2u);
    EXPECT_EQ(runs[0].frames, 50u);
    EXPECT_EQ(runs[1].offset, 50u);
    EXPECT_EQ(runs[1].frames, 78u);
    EXPECT_EQ(runs[1].position, 1000u);
}

TEST(Small_BlockWalk, BlockWalkTurnsAsOftenAsALoopShorterThanTheBlockEnds)
{
    SushiDSP::Transport transport;
    transport.set_loop(0, 100);
    transport.seek(90);

    EXPECT_EQ(lengths_of(transport, 256), (std::vector<std::uint32_t>{10, 100, 100, 46}));
}

TEST(Small_BlockWalk, BlockWalkCoversHalfTheTimelineAtHalfSpeed)
{
    SushiDSP::Transport transport;
    transport.set_speed(0.5);

    const std::vector<SushiDSP::BlockRun> runs = runs_of(transport, 256);

    ASSERT_EQ(runs.size(), 1u);
    EXPECT_EQ(runs[0].distance, 128u);
}

TEST(Small_BlockWalk, BlockWalkEndsWhereTheTransportAdvancesTo)
{
    SushiDSP::Transport transport;
    transport.set_loop(0, 100);
    transport.set_speed(0.75);
    transport.seek(90);
    transport.play();
    const std::vector<SushiDSP::BlockRun> runs = runs_of(transport, 128);

    transport.advance(128);

    EXPECT_EQ(runs.back().position + runs.back().distance, transport.position_frames());
}

TEST_P(Small_BlockRunFramesTo, FramesToCountsTheOutputFramesUntilATimelineFrame)
{
    SushiDSP::Transport transport;
    transport.seek(1000);
    transport.set_speed(GetParam().speed);

    EXPECT_EQ(runs_of(transport, 256).at(0).frames_to(GetParam().timeline_frame),
              GetParam().frames);
}

INSTANTIATE_TEST_SUITE_P(
    Rows, Small_BlockRunFramesTo,
    ::testing::Values(FramesToRow{"BeforeTheRun", 1.0, 900, 0},
                      FramesToRow{"AtItsFirstFrame", 1.0, 1000, 0},
                      FramesToRow{"InsideIt", 1.0, 1010, 10},
                      FramesToRow{"InsideItAtHalfSpeed", 0.5, 1010, 20},
                      FramesToRow{"PastIt", 1.0, 9000, 256}),
    [](const ::testing::TestParamInfo<FramesToRow>& info)
    {
        return std::string(info.param.name);
    });
