/**************************************************************************/
/* test_antialiased_transfer.cpp                                          */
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
 * @file test_antialiased_transfer.cpp
 * @brief Tests the antialiased output of a stage from sample to sample.
 * @author Mustafa Garip
 */

#include <cmath>
#include <limits>
#include <string>

#include <gtest/gtest.h>

#include "tolerance.hpp"

#include <SushiDSP/foundation/circuits/stages/antialiased_transfer.hpp>

#include "foundation/circuits/stages/grid_reference.hpp"

namespace
{
    using SushiDSP::AntialiasedTransfer;
    using TestSupport::K_JMC;

    AntialiasedTransfer make_stage()
    {
        return AntialiasedTransfer(TestSupport::transfer_of(K_JMC));
    }

    /// @brief Returns the second of two samples' outputs after a reset.
    float second_output(AntialiasedTransfer& stage, float first, float second)
    {
        stage.reset();
        stage.process(first);
        return stage.process(second);
    }

    /// @brief Names two inputs in a row.
    struct PairRow
    {
            const char* name;
            float first;
            float second;
    };

    const PairRow K_PAIR_ROWS[] = {
        {"DeepSupplySide", -5.0f, -4.9f}, {"NearZeroRising", 0.0f, 0.1f},
        {"DeepBottomSide", 4.9f, 5.0f},   {"WholeSwingUp", -30.0f, 30.0f},
        {"WholeSwingDown", 30.0f, -30.0f}, {"FromFarPastTheSupplySide", -150.0f, 1.0f}, {"PastBothEnds", -150.0f, 40.0f},
    };

    /// @brief Names an input that is no voltage.
    struct BrokenRow
    {
            const char* name;
            float input;
    };

    const BrokenRow K_BROKEN_ROWS[] = {
        {"NotANumber", std::numeric_limits<float>::quiet_NaN()},
        {"PlusInfinity", std::numeric_limits<float>::infinity()},
        {"MinusInfinity", -std::numeric_limits<float>::infinity()},
        {"TheLargestFloat", std::numeric_limits<float>::max()},
    };
} // namespace

class Small_AntialiasedTransferPair : public ::testing::TestWithParam<PairRow>
{
};

TEST_P(Small_AntialiasedTransferPair, ASampleIsTheMeanOfTheTransferSinceTheOneBefore)
{
    const PairRow& row = GetParam();
    AntialiasedTransfer stage = make_stage();
    const SushiDSP::TabulatedTransfer table(TestSupport::transfer_of(K_JMC));
    const double mean = (table.antiderivative(row.second) - table.antiderivative(row.first)) /
                        (static_cast<double>(row.second) - row.first);

    EXPECT_FLOAT_EQ(second_output(stage, row.first, row.second), static_cast<float>(mean));
}

INSTANTIATE_TEST_SUITE_P(Pairs, Small_AntialiasedTransferPair, ::testing::ValuesIn(K_PAIR_ROWS),
                         [](const ::testing::TestParamInfo<PairRow>& info)
                         {
                             return std::string(info.param.name);
                         });

TEST_P(Small_AntialiasedTransferPair, TheMeanCountsWhatLiesPastThePlatesReach)
{
    const PairRow& row = GetParam();
    AntialiasedTransfer stage = make_stage();

    const float actual = second_output(stage, row.first, row.second);

    const double expected = TestSupport::mean_plate(K_JMC, row.first, row.second);
    EXPECT_NEAR(actual, expected,
                TestSupport::mean_plate_error(K_JMC, row.first, row.second) +
                    4.0 * TestSupport::kU * std::fabs(expected));
}

TEST(Small_AntialiasedTransfer, ARepeatedSampleGivesThePlainTransfer)
{
    AntialiasedTransfer stage = make_stage();
    const float repeated = second_output(stage, 2.4f, 2.4f);

    EXPECT_NEAR(repeated, TestSupport::reference_plate(K_JMC, 2.4f),
                TestSupport::plate_error(K_JMC, 2.4f));
}

TEST(Small_AntialiasedTransfer, TheOutputIsContinuousWhereTheMeanGivesWayToTheMidpoint)
{
    // Around 0 V floats lie dense enough to put two steps 1 % either side of the smallest one.
    constexpr double K_SMALLEST = AntialiasedTransfer::K_SMALLEST_STEP_VOLTS;
    AntialiasedTransfer stage = make_stage();
    const float under = second_output(stage, 0.0f, static_cast<float>(0.99 * K_SMALLEST));
    const float over = second_output(stage, 0.0f, static_cast<float>(1.01 * K_SMALLEST));

    // The midpoints lie 1 % of the step apart, and the plate moves at most the gain times that.
    EXPECT_NEAR(under, over, K_JMC.gain * 0.01 * K_SMALLEST + 1.0e-6);
}

TEST(Small_AntialiasedTransfer, ResetMakesTheNextSampleThePlainTransfer)
{
    AntialiasedTransfer fresh = make_stage();
    AntialiasedTransfer used = make_stage();
    used.process(-3.0f);
    used.process(0.5f);

    used.reset();

    EXPECT_EQ(used.process(1.0f), fresh.process(1.0f));
}

class Small_AntialiasedTransferBroken : public ::testing::TestWithParam<BrokenRow>
{
};

TEST_P(Small_AntialiasedTransferBroken, ABrokenSampleRepeatsTheOneBeforeIt)
{
    AntialiasedTransfer broken = make_stage();
    AntialiasedTransfer repeating = make_stage();

    EXPECT_EQ(second_output(broken, 1.5f, GetParam().input),
              second_output(repeating, 1.5f, 1.5f));
    EXPECT_EQ(broken.process(-2.0f), repeating.process(-2.0f));
}

INSTANTIATE_TEST_SUITE_P(Inputs, Small_AntialiasedTransferBroken,
                         ::testing::ValuesIn(K_BROKEN_ROWS),
                         [](const ::testing::TestParamInfo<BrokenRow>& info)
                         {
                             return std::string(info.param.name);
                         });
