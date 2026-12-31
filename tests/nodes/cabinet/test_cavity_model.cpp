/**************************************************************************/
/* test_cavity_model.cpp                                                  */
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
 * @file test_cavity_model.cpp
 * @brief Tests the air in a box against its stiffness, its volume, reciprocity and energy.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <complex>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>
#include <SushiDSP/nodes/cabinet/cavity_model.hpp>

#include "tolerance.hpp"

namespace
{
    using Complex = std::complex<double>;
    using SushiDSP::CabinetLayout;
    using SushiDSP::CavityModel;
    namespace Acoustics = SushiDSP::Acoustics;

    /// @brief Bounds a box against its low-frequency limit at 10 Hz, where a wave is 34 m long.
    constexpr double K_LIMIT_BOUND = 0.03;

    /// @brief Bounds sums that add the same products in another order.
    constexpr double K_ROUNDING = 1.0e-9;

    /// @brief Returns the least resistance a piston in a box meets from 20 Hz to 20 kHz.
    double least_resistance(const CavityModel& cavity)
    {
        double least = cavity.respond(20.0).pressure[0].real();
        for (double hz = 20.0; hz < 20000.0; hz *= 1.02)
        {
            least = std::min(least, cavity.respond(hz).pressure[0].real());
        }
        return least;
    }

    /// @brief Returns a 1x12 with that much of its back open.
    SushiDSP::CabinetBuild box(float opening)
    {
        SushiDSP::CabinetBuild build = SushiDSP::build_of(CabinetLayout::OneByTwelve);
        build.back_opening = opening;
        return build;
    }

    /// @brief Returns the flow that leaves through the whole opening.
    Complex leaving(const SushiDSP::CavityResponse& response)
    {
        Complex flow = 0.0;
        for (const Complex& patch : response.opening)
        {
            flow += patch;
        }
        return flow;
    }

    /// @brief Expects a value within a bound.
    void expect_within(double computed, double reference, double bound)
    {
        EXPECT_TRUE(
            TestSupport::is_within(TestSupport::measure_error(computed, reference, bound, 1.0)))
            << computed << " against " << reference;
    }
} // namespace

TEST(Small_CavityModel, AClosedBoxIsASpringOfItsVolume)
{
    const CavityModel cavity(box(0.0f), {{{0.0, 0.0}, 0.128}});

    const double pressure = std::abs(cavity.respond(10.0).pressure[0]);

    const double turn = 2.0 * Acoustics::K_PI * 10.0;
    const double spring = Acoustics::K_AIR_DENSITY * Acoustics::K_SOUND_SPEED *
                          Acoustics::K_SOUND_SPEED / (turn * cavity.volume_m3());
    expect_within(pressure / spring, 1.0, K_LIMIT_BOUND);
}

TEST(Small_CavityModel, TwoConesHearEachOtherAlike)
{
    const CavityModel cavity(box(0.0f), {{{-0.05, 0.02}, 0.1}, {{0.04, -0.06}, 0.06}});

    const SushiDSP::CavityResponse response = cavity.respond(700.0);

    expect_within(std::abs(response.pressure[1] / response.pressure[2] - 1.0), 0.0, K_ROUNDING);
}

TEST(Small_CavityModel, AClosedBoxHasNoPatches)
{
    EXPECT_TRUE(CavityModel(box(0.0f), {}).patches().empty());
}

TEST(Small_CavityModel, WhatAConePushesInLeavesThroughTheOpenBack)
{
    const CavityModel cavity(box(1.0f), {{{0.0, 0.0}, 0.128}});

    expect_within(std::abs(leaving(cavity.respond(10.0))), 1.0, K_LIMIT_BOUND);
}

TEST(Small_CavityModel, AnOpenBackTakesThePressureOffTheCone)
{
    const CavityModel closed(box(0.0f), {{{0.0, 0.0}, 0.128}});
    const CavityModel open(box(1.0f), {{{0.0, 0.0}, 0.128}});

    EXPECT_LT(std::abs(open.respond(40.0).pressure[0]),
              0.1 * std::abs(closed.respond(40.0).pressure[0]));
}

TEST(Small_CavityModel, AnOpenBackNeverGivesTheConeEnergy)
{
    const CavityModel cavity(box(1.0f), {{{0.0, 0.0}, 0.128}});

    EXPECT_GE(least_resistance(cavity), 0.0);
}
