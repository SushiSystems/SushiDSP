/**************************************************************************/
/* test_conducting_grid.cpp                                               */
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
 * @file test_conducting_grid.cpp
 * @brief Tests the grid node's root against a bisection of the same node equation.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cmath>
#include <string>

#include <gtest/gtest.h>

#include "tolerance.hpp"

#include <SushiDSP/foundation/circuits/stages/conducting_grid.hpp>

#include "foundation/circuits/stages/grid_reference.hpp"
#include "foundation/circuits/stages/newton_overload.hpp"

namespace
{
    using TestSupport::K_JMC;

    SushiDSP::ConductingGrid make_grid()
    {
        return SushiDSP::ConductingGrid(K_JMC.source_resistance, K_JMC.grid_leak_resistance,
                                        K_JMC.cathode_bias, K_JMC.gain, K_JMC.law, K_JMC.swing);
    }

    /// @brief Holds a name and an input in volts.
    struct InputRow
    {
            const char* name;
            double input_volts;
    };

    const InputRow kNormanInputs[] = {
        {"BelowTheKnee", 0.1}, {"OnTheKnee", 1.5}, {"PastTheKnee", 3.0}, {"WellPastTheKnee", 8.0}};

    std::string row_name(const ::testing::TestParamInfo<InputRow>& info)
    {
        return info.param.name;
    }
} // namespace

TEST(Small_ConductingGrid, FollowsTheSourceDividerBelowTheCathode)
{
    // 3 V in is 2.9703 V of excursion. See tests/foundation/circuits/stages/README.md.
    SushiDSP::ConductingGrid grid = make_grid();
    const double expected = -3.0 * TestSupport::divider(K_JMC);
    const double tail_volts =
        K_JMC.source_resistance * K_JMC.law.scale_amps *
        TestSupport::softplus((K_JMC.cathode_bias + expected - K_JMC.law.threshold_volts) /
                              K_JMC.law.transition_volts);

    EXPECT_TRUE(TestSupport::is_within(TestSupport::measure_error(
        grid.process_sample(-3.0f), expected, TestSupport::grid_error(K_JMC, -3.0) + tail_volts)));
}

class Small_ConductingGridNorman : public ::testing::TestWithParam<InputRow>
{
};

TEST_P(Small_ConductingGridNorman, ReturnsTheRootOfTheNormanNodeEquationOnTheFirstSample)
{
    // A bisection is the oracle. See tests/foundation/circuits/stages/README.md.
    const double input = GetParam().input_volts;
    SushiDSP::ConductingGrid grid = make_grid();

    EXPECT_TRUE(TestSupport::is_within(TestSupport::measure_error(
        grid.process_sample(static_cast<float>(input)),
        TestSupport::reference_excursion(K_JMC, input), TestSupport::grid_error(K_JMC, input))));
}

INSTANTIATE_TEST_SUITE_P(Inputs, Small_ConductingGridNorman, ::testing::ValuesIn(kNormanInputs),
                         row_name);

TEST(Small_ConductingGrid, ResetReturnsTheWarmStartToTheBias)
{
    SushiDSP::ConductingGrid driven = make_grid();
    SushiDSP::ConductingGrid fresh = make_grid();
    driven.process_sample(8.0f);

    driven.reset();

    // Both grids run the same operations from the same state, so the roots are the same float.
    EXPECT_EQ(driven.process_sample(0.01f), fresh.process_sample(0.01f));
}

TEST(Medium_ConductingGrid, NoSolveStopsAtItsIterationCapUnderOverload)
{
    SushiDSP::ConductingGrid grid = make_grid();

    EXPECT_EQ(TestSupport::newton_caps_under_overload(grid), 0u);
}
