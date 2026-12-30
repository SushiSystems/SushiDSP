/**************************************************************************/
/* test_tabulated_transfer.cpp                                            */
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
 * @file test_tabulated_transfer.cpp
 * @brief Tests the table of a stage's output and of its integral.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <string>

#include <gtest/gtest.h>

#include "tolerance.hpp"

#include <SushiDSP/foundation/circuits/stages/tabulated_transfer.hpp>

#include "foundation/circuits/stages/grid_reference.hpp"

namespace
{
    using TestSupport::GridCircuit;
    using TestSupport::K_EL34;
    using TestSupport::K_JMC;
    using TestSupport::K_V5A;

    const GridCircuit* const K_CIRCUITS[] = {&K_JMC, &K_V5A, &K_EL34};

    /// @brief Holds an input interval.
    struct IntervalRow
    {
            const char* name;
            double low;
            double high;
    };

    const IntervalRow K_INTERVAL_ROWS[] = {
        {"InsideTheKnee", -1.0, 1.0},      {"AcrossTheKnee", 0.0, 6.0},
        {"AcrossBothCeilings", -2.0, 4.0}, {"WholeRange", -30.0, 30.0},
        {"NarrowPastTheKnee", 4.0, 4.01},
    };

    /// @brief Returns the table of a circuit's transfer.
    SushiDSP::TabulatedTransfer table_of(const GridCircuit& c)
    {
        return SushiDSP::TabulatedTransfer(TestSupport::transfer_of(c));
    }

    /// @brief Returns the largest distance of a table's output from the bisected plate over inputs
    /// from -90 V to 90 V, at steps that share no place with the knots.
    double largest_error(const GridCircuit& c)
    {
        const SushiDSP::TabulatedTransfer table = table_of(c);
        double largest = 0.0;
        for (double input = -90.0; input < 90.0; input += 0.0317)
        {
            largest = std::max(largest,
                               std::fabs(table.output(input) - TestSupport::reference_plate(c, input)));
        }
        return largest;
    }
} // namespace

class Small_TabulatedTransferCircuit : public ::testing::TestWithParam<const GridCircuit*>
{
};

TEST_P(Small_TabulatedTransferCircuit, TheOutputIsTheStagesOwnBetweenTheKnots)
{
    // A bisection of Kirchhoff's law is the oracle. See tests/foundation/circuits/stages/README.md.
    EXPECT_LT(largest_error(*GetParam()), TestSupport::table_error(*GetParam()));
}

INSTANTIATE_TEST_SUITE_P(Circuits, Small_TabulatedTransferCircuit, ::testing::ValuesIn(K_CIRCUITS),
                         [](const ::testing::TestParamInfo<const GridCircuit*>& info)
                         {
                             return std::string(info.param->name);
                         });

class Small_TabulatedTransferInterval : public ::testing::TestWithParam<IntervalRow>
{
};

TEST_P(Small_TabulatedTransferInterval, TheAntiderivativeGrowsByTheMeanOutputTimesTheStep)
{
    const IntervalRow& row = GetParam();
    const SushiDSP::TabulatedTransfer table = table_of(K_JMC);

    const double mean = (table.antiderivative(row.high) - table.antiderivative(row.low)) /
                        (row.high - row.low);

    EXPECT_NEAR(mean, TestSupport::mean_plate(K_JMC, row.low, row.high),
                TestSupport::mean_plate_error(K_JMC, row.low, row.high));
}

INSTANTIATE_TEST_SUITE_P(Intervals, Small_TabulatedTransferInterval,
                         ::testing::ValuesIn(K_INTERVAL_ROWS),
                         [](const ::testing::TestParamInfo<IntervalRow>& info)
                         {
                             return std::string(info.param.name);
                         });

TEST(Small_TabulatedTransfer, TheOutputStandsStillPastBothEnds)
{
    const SushiDSP::TabulatedTransfer table = table_of(K_JMC);

    EXPECT_EQ(table.output(-1.0e6), table.output(-2.0e6));
    EXPECT_EQ(table.output(1.0e6), table.output(2.0e6));
    EXPECT_NEAR(table.output(-1.0e6), K_JMC.swing.headroom_to_supply_volts, 1.0e-6);
    EXPECT_NEAR(table.output(1.0e6), -K_JMC.swing.headroom_to_bottom_volts, 1.0e-6);
}

TEST(Small_TabulatedTransfer, TheTableMeetsWhatLiesPastItsEnds)
{
    const SushiDSP::ConductingGridTransfer transfer = TestSupport::transfer_of(K_JMC);
    const SushiDSP::TabulatedTransfer table = table_of(K_JMC);
    for (const double excursion :
         {transfer.lowest_excursion_volts(), transfer.highest_excursion_volts()})
    {
        const double end = transfer.at(excursion).input_volts;
        const double inside = std::nextafter(end, 0.0);
        const double outside = std::nextafter(end, 2.0 * end);

        EXPECT_NEAR(table.output(inside), table.output(outside), 1.0e-6);
        EXPECT_NEAR(table.antiderivative(inside), table.antiderivative(outside), 1.0e-6);
    }
}
