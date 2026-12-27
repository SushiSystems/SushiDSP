/**************************************************************************/
/* test_triode_operating_point.cpp                                        */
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
 * @file test_triode_operating_point.cpp
 * @brief Tests the resting point and the transfer solved for a 12AX7 stage.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <array>

#include <SushiDSP/foundation/circuits/models/triode12_ax7.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_operating_point.hpp>

namespace
{
    /// @brief 100 kilohms and 1.5 kilohms under 300 V, into a megohm.
    constexpr SushiDSP::TriodeCircuit K_CIRCUIT{300.0, 100.0e3, 1500.0, 1.0e6};

    /// @brief The plate resistor beside the load.
    constexpr double K_LOAD_OHMS = 100.0e3 * 1.0e6 / (100.0e3 + 1.0e6);

    /// @brief Returns the Koren law's plate current at a solved point.
    double koren_amps(const SushiDSP::TriodeOperatingPoint& point)
    {
        std::array<double, 2> amps{};
        SushiDSP::Triode12AX7{}.current(
            {-point.cathode_volts, point.plate_volts - point.cathode_volts}, amps);
        return amps[1];
    }
} // namespace

TEST(Small_TriodeOperatingPoint, TheRestingPointLiesOnTheKorenLaw)
{
    const SushiDSP::TriodeOperatingPoint point = SushiDSP::solve_triode_operating_point(K_CIRCUIT);

    EXPECT_NEAR(point.plate_current_amps / koren_amps(point), 1.0, 1.0e-9);
}

TEST(Small_TriodeOperatingPoint, TheRestingPointLiesOnTheLoadLine)
{
    const SushiDSP::TriodeOperatingPoint point = SushiDSP::solve_triode_operating_point(K_CIRCUIT);

    EXPECT_NEAR(point.cathode_volts, point.plate_current_amps * 1500.0, 1.0e-9);
    EXPECT_NEAR(point.plate_volts, 300.0 - point.plate_current_amps * 100.0e3, 1.0e-9);
}

TEST(Small_TriodeOperatingPoint, TheGainIsTheTubesDividerIntoItsLoad)
{
    const SushiDSP::TriodeOperatingPoint point = SushiDSP::solve_triode_operating_point(K_CIRCUIT);
    const double mu = point.amplification_factor;

    for (const double cathode_ohms : {0.0, 1500.0})
    {
        const double expected =
            mu * K_LOAD_OHMS /
            (K_LOAD_OHMS + point.plate_resistance_ohms + (mu + 1.0) * cathode_ohms);
        EXPECT_NEAR(SushiDSP::solve_triode_transfer(K_CIRCUIT, point, cathode_ohms).gain / expected,
                    1.0, 1.0e-6)
            << cathode_ohms;
    }
}

TEST(Small_TriodeOperatingPoint, ABypassedStageConductsWhenItsGridHasRisenByTheCathodesVoltage)
{
    const SushiDSP::TriodeOperatingPoint point = SushiDSP::solve_triode_operating_point(K_CIRCUIT);

    EXPECT_FLOAT_EQ(SushiDSP::solve_triode_transfer(K_CIRCUIT, point, 0.0).conduction_bias_volts,
                    -static_cast<float>(point.cathode_volts));
}

TEST(Small_TriodeOperatingPoint, ADirectCoupledFollowerStopsThePlateBeforeTheSupply)
{
    SushiDSP::TriodeCircuit followed = K_CIRCUIT;
    followed.driven_load_ohms = 0.0;
    followed.cathode_resistor_ohms = 820.0; // At 1.5 kilohms the plate rests above the follower.
    const SushiDSP::TriodeOperatingPoint point = SushiDSP::solve_triode_operating_point(followed);
    const float free =
        SushiDSP::solve_triode_transfer(followed, point, 0.0).plate_swing.headroom_to_supply_volts;
    followed.follower_resistor_ohms = 100.0e3;
    const float held =
        SushiDSP::solve_triode_transfer(followed, point, 0.0).plate_swing.headroom_to_supply_volts;

    EXPECT_LT(held, free);
    EXPECT_GT(held, 0.0f);
}
