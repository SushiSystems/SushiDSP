/**************************************************************************/
/* test_input_history.cpp                                                 */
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
 * @file test_input_history.cpp
 * @brief Tests what InputHistory keeps of the input it hears.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/nodes/capture/input_history.hpp>

namespace
{
    /// @brief Holds a rate at which one second of history is a hundred frames.
    constexpr double K_RATE = 100.0;

    /// @brief Returns the numbers from one on.
    std::vector<float> counted(std::size_t count, float first = 0.0f)
    {
        std::vector<float> values(count);
        std::iota(values.begin(), values.end(), first);
        return values;
    }

    /// @brief Writes 0, 1, 2 and on into a history, sixteen frames a block.
    void write_counted(SushiDSP::InputHistory& history, std::size_t blocks)
    {
        const std::vector<float> samples = counted(blocks * 16);
        for (std::size_t block = 0; block < blocks; ++block)
        {
            history.write(samples.data() + block * 16, 16);
        }
    }
} // namespace

TEST(Small_InputHistory, InputHistoryGivesBackWhatItHeard)
{
    SushiDSP::InputHistory history(K_RATE, 1.0);

    write_counted(history, 4);

    EXPECT_EQ(history.frames_heard(), 64u);
    EXPECT_EQ(history.copy_from(0), counted(64));
}

TEST(Small_InputHistory, InputHistoryOffersTheLastStretchInOrderAfterItsMemoryWasFilled)
{
    SushiDSP::InputHistory history(K_RATE, 1.0);

    // The memory takes 300 frames, so 640 went round it twice.
    write_counted(history, 40);

    EXPECT_EQ(history.oldest_frame(), 540u);
    EXPECT_EQ(history.copy_from(0), counted(100, 540.0f));
}

TEST(Small_InputHistory, InputHistoryCopiesFromTheFrameAskedFor)
{
    SushiDSP::InputHistory history(K_RATE, 1.0);
    write_counted(history, 4);

    EXPECT_EQ(history.copy_from(60), counted(4, 60.0f));
}

TEST(Small_InputHistory, InputHistoryHasNothingNewerThanItsLastFrame)
{
    SushiDSP::InputHistory history(K_RATE, 1.0);
    write_counted(history, 4);

    EXPECT_TRUE(history.copy_from(64).empty());
}

TEST(Small_InputHistory, WritePerformsNoHeapAllocation)
{
    SushiDSP::InputHistory history(K_RATE, 1.0);
    const std::vector<float> block = counted(16);
    SushiDSP::test::AllocationTrap trap;

    trap.arm();
    history.write(block.data(), 16);
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
