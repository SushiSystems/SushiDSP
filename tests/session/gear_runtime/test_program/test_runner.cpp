/**************************************************************************/
/* test_runner.cpp                                                        */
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
 * @file test_runner.cpp
 * @brief Tests the runner that puts a person's class behind the functions SushiDSP calls.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/session/gear_runtime/program.hpp>

namespace
{
    namespace Abi = SushiDSP::ProgramAbi;

    /// @brief Adds up what it hears, times a gain, plus an offset; its rate is readable.
    class Summing
    {
        public:
            static constexpr SushiDSP::Programs::Knob K_KNOBS[] = {
                {"gain", "Gain", "", 0.0f, 10.0f, 2.0f},
                {"offset", "Offset", "V", -1.0f, 1.0f, 0.5f},
            };
            static constexpr int K_OVERSAMPLING = 4;

            void prepare(double sample_rate)
            {
                rate_ = static_cast<float>(sample_rate);
            }

            void set_knob(int knob, float value)
            {
                (knob == 0 ? gain_ : offset_) = value;
            }

            float process(float sample)
            {
                sum_ += sample;
                return rate_ + gain_ * sum_ + offset_;
            }

        private:
            float rate_ = 0.0f, gain_ = 0.0f, offset_ = 0.0f, sum_ = 0.0f;
    };

    constexpr float K_RATE = 1000.0f;

    /// @brief Holds a prepared runner and the block it works on.
    class Small_Program : public ::testing::Test
    {
        protected:
            /// @brief Returns the last of a few samples the runner makes of ones.
            float played(int samples)
            {
                std::fill_n(block_, samples, 1.0f);
                runner_.process(samples);
                return block_[samples - 1];
            }

            SushiDSP::Programs::Runner<Summing> runner_;
            float* block_ = runner_.prepare(K_RATE);
    };
} // namespace

TEST_F(Small_Program, ItStartsAtItsRateWithEveryKnobAtItsStart)
{
    EXPECT_FLOAT_EQ(played(1), K_RATE + 2.0f + 0.5f);
}

TEST_F(Small_Program, AMovedKnobIsHeard)
{
    runner_.set_knob(0, 3.0f);

    EXPECT_FLOAT_EQ(played(2), K_RATE + 6.0f + 0.5f);
}

TEST_F(Small_Program, AResetForgetsTheSoundAndKeepsTheKnobs)
{
    runner_.set_knob(0, 3.0f);
    played(8);

    runner_.reset();

    EXPECT_FLOAT_EQ(played(1), K_RATE + 3.0f + 0.5f);
}

TEST_F(Small_Program, PreparingAgainPutsTheKnobsBack)
{
    runner_.set_knob(0, 3.0f);
    played(8);

    runner_.prepare(2.0 * K_RATE);

    EXPECT_FLOAT_EQ(played(1), 2.0f * K_RATE + 2.0f + 0.5f);
}

TEST_F(Small_Program, ItsKnobsAreReadByNumber)
{
    EXPECT_EQ(runner_.K_KNOB_COUNT, 2);
    EXPECT_STREQ(runner_.text(1, static_cast<int>(Abi::KnobText::Id)), "offset");
    EXPECT_STREQ(runner_.text(1, static_cast<int>(Abi::KnobText::Label)), "Offset");
    EXPECT_STREQ(runner_.text(1, static_cast<int>(Abi::KnobText::Unit)), "V");
    EXPECT_FLOAT_EQ(runner_.value(1, static_cast<int>(Abi::KnobValue::Lowest)), -1.0f);
    EXPECT_FLOAT_EQ(runner_.value(1, static_cast<int>(Abi::KnobValue::Highest)), 1.0f);
    EXPECT_FLOAT_EQ(runner_.value(1, static_cast<int>(Abi::KnobValue::Start)), 0.5f);
}
