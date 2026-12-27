/**************************************************************************/
/* test_program_slot.cpp                                                  */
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
 * @file test_program_slot.cpp
 * @brief Tests a place a program can stand in, with a program and without.
 * @author Mustafa Garip
 */

#include <array>
#include <memory>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/amplifier/program_slot.hpp>

#include "counting_stage.hpp"

namespace
{
    constexpr std::array<float, 1> K_PANEL{0.25f};

    /// @brief Holds a slot with a counting stage and one sample on either side of it.
    class Small_ProgramSlot : public ::testing::Test
    {
        protected:
            /// @brief Runs the sample through the slot.
            const float* run(SushiDSP::ProgramSlot& slot)
            {
                return slot.run(SushiDSP::PanelValues(K_PANEL.data()), &input_, &output_, 1);
            }

            SushiDSP::ProgramSlot empty_;
            SushiDSP::ProgramSlot filled_{std::make_unique<TestSupport::CountingStage>()};
            float input_ = 1.0f;
            float output_ = -1.0f;
    };
} // namespace

TEST_F(Small_ProgramSlot, AnEmptySlotLeavesTheSignalWhereItIs)
{
    EXPECT_FALSE(empty_.is_filled());
    EXPECT_EQ(run(empty_), &input_);
    EXPECT_EQ(output_, -1.0f);
}

TEST_F(Small_ProgramSlot, AProgramWritesItsSamplesUnderThePanel)
{
    EXPECT_TRUE(filled_.is_filled());
    EXPECT_EQ(run(filled_), &output_);
    EXPECT_EQ(output_, 1.25f);
}

TEST_F(Small_ProgramSlot, AResetReachesTheProgram)
{
    run(filled_);
    filled_.reset();
    run(filled_);

    EXPECT_EQ(output_, 1.25f);
}
