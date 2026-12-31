/**************************************************************************/
/* test_sphere_diffraction.cpp                                            */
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
 * @file test_sphere_diffraction.cpp
 * @brief Tests the sound round a sphere against its two limits.
 * @author Mustafa Garip
 */

#include <cmath>
#include <complex>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/sphere_diffraction.hpp>

#include "tolerance.hpp"

namespace
{
    using SushiDSP::SphereDiffraction;

    constexpr double K_PI = 3.14159265358979323846;
    constexpr double K_RADIUS_M = 0.3;

    /// @brief Bounds the slow limit at 1 Hz, where the sphere is 1/180 of a wave round.
    constexpr double K_SLOW_BOUND = 0.02;

    /// @brief Bounds the fast limit at 8 kHz, 44 waves round; what is left is the ripple of the
    /// sphere's far side.
    constexpr double K_FAST_BOUND = 0.05;

    /// @brief Returns the gain in front of the source when nothing travels: the potential of a
    /// source on a hard sphere, summed over its harmonics, over that of a source in a wall.
    double still_gain(double radius, double height)
    {
        const double ratio = radius / (radius + height);
        double power = ratio;
        double sum = 0.0;
        for (int order = 0; order < 400; ++order)
        {
            sum += (2.0 * order + 1.0) / (order + 1.0) * power;
            power *= ratio;
        }
        return 0.5 * height / radius * sum;
    }

    /// @brief Expects a gain within a bound.
    void expect_within(double computed, double reference, double bound)
    {
        EXPECT_TRUE(
            TestSupport::is_within(TestSupport::measure_error(computed, reference, bound, 1.0)))
            << computed << " against " << reference;
    }
} // namespace

TEST(Small_SphereDiffraction, SlowSoundIsHeardAsLaplacesSphereGivesIt)
{
    const SphereDiffraction sphere(K_RADIUS_M, 1.0);

    const double gain = std::abs(SphereDiffraction::gain_at(sphere.gains(1.0), 0.0));

    expect_within(gain, still_gain(K_RADIUS_M, 1.0), K_SLOW_BOUND);
}

TEST(Small_SphereDiffraction, FastSoundInFrontIsHeardAsFromAWall)
{
    const SphereDiffraction sphere(K_RADIUS_M, 1.0);

    const double gain = std::abs(SphereDiffraction::gain_at(sphere.gains(8000.0), 0.0));

    expect_within(gain, 1.0, K_FAST_BOUND);
}

TEST(Small_SphereDiffraction, FastSoundDoesNotReachTheShadow)
{
    const SphereDiffraction sphere(K_RADIUS_M, 1.0);

    const double gain = std::abs(SphereDiffraction::gain_at(sphere.gains(8000.0), 0.85 * K_PI));

    EXPECT_LT(gain, 0.1);
}

TEST(Small_SphereDiffraction, TheStraightWayIsTheOneToTheFront)
{
    const SphereDiffraction sphere(K_RADIUS_M, 1.0);

    EXPECT_EQ(sphere.angle_for(1.0), 0.0);
}
