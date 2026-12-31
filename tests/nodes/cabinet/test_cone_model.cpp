/**************************************************************************/
/* test_cone_model.cpp                                                    */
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
 * @file test_cone_model.cpp
 * @brief Tests the shell model of a speaker's cone against its data sheet and against reciprocity.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <complex>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cone_model.hpp>
#include <SushiDSP/nodes/cabinet/speaker_model.hpp>

#include "tolerance.hpp"

namespace
{
    using Complex = std::complex<double>;

    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Bounds the cone against a rigid piston far below its first break-up: what a data
    /// sheet's resonance and mass are good for.
    constexpr double K_DATA_SHEET_BOUND = 0.05;

    /// @brief Bounds a ring that moves with the coil: 1 dB, the least change of level heard. The
    /// suspension holds the rim back by 5 to 7 % however slowly the cone moves.
    constexpr double K_ONE_DECIBEL = 0.122;

    /// @brief Bounds two solves of one matrix against each other. Its condition is the ratio of
    /// the paper's stretch to the suspension's, near 1e8, times the double's rounding.
    constexpr double K_SOLVE_BOUND = 1.0e-6;

    /// @brief Returns the area all rings cover.
    double area_of(const SushiDSP::ConeModel& cone)
    {
        double area = 0.0;
        for (const SushiDSP::ConeRing& ring : cone.rings())
        {
            area += ring.area_m2;
        }
        return area;
    }

    /// @brief Returns the flow of all rings for 1 N on the coil.
    Complex flow_by_force(const SushiDSP::ConeModel& cone, const SushiDSP::ConeMotion& motion)
    {
        Complex flow = 0.0;
        for (std::size_t ring = 0; ring < cone.rings().size(); ++ring)
        {
            flow += motion.by_force[ring] * cone.rings()[ring].area_m2;
        }
        return flow;
    }

    /// @brief Returns the speed of a rigid cone of the data sheet for 1 N on the coil. The sheet's
    /// mass counts the air behind the cone, which the box adds and a cone alone does not carry.
    Complex rigid_speed(const SushiDSP::SpeakerModel& speaker, double hz)
    {
        const double turn = 2.0 * K_PI * hz;
        const double friction =
            2.0 * K_PI * speaker.resonance_hz * speaker.moving_mass_kg / speaker.mechanical_q;
        const double air_behind =
            speaker.window_mass() * speaker.cone_area_m2 * speaker.cone_area_m2;
        return 1.0 / Complex(friction, turn * (speaker.moving_mass_kg - air_behind) -
                                           speaker.suspension_stiffness() / turn);
    }

    /// @brief Returns how far the ring that strays most is from the coil's speed, over it.
    double widest_stray(const SushiDSP::ConeMotion& motion)
    {
        const Complex coil = motion.by_force[SushiDSP::ConeModel::neck()];
        double widest = 0.0;
        for (const Complex& speed : motion.by_force)
        {
            widest = std::max(widest, std::abs(speed - coil) / std::abs(coil));
        }
        return widest;
    }

    class Small_ShippedCone : public ::testing::TestWithParam<SushiDSP::SpeakerModel>
    {
    };
} // namespace

TEST(Small_ConeModel, TheRingsCoverTheAreaOfTheDataSheet)
{
    const SushiDSP::SpeakerModel& speaker = SushiDSP::speaker_models().front();
    const SushiDSP::ConeModel cone(speaker);

    const double area = area_of(cone);

    EXPECT_TRUE(TestSupport::is_within(
        TestSupport::measure_error(area / speaker.cone_area_m2, 1.0, K_DATA_SHEET_BOUND)))
        << area;
}

TEST(Small_ConeModel, FarBelowBreakUpItMovesAsTheDataSheetsPiston)
{
    const SushiDSP::SpeakerModel& speaker = SushiDSP::speaker_models().front();
    const SushiDSP::ConeModel cone(speaker);

    const double flow = std::abs(flow_by_force(cone, cone.move(40.0)));

    const double rigid = std::abs(rigid_speed(speaker, 40.0)) * speaker.cone_area_m2;
    EXPECT_TRUE(
        TestSupport::is_within(TestSupport::measure_error(flow / rigid, 1.0, K_DATA_SHEET_BOUND)))
        << flow / rigid;
}

TEST(Small_ConeModel, ThePushOfTheAirMovesTheCoilAsThePushOfTheCoilMovesTheAir)
{
    const SushiDSP::ConeModel cone(SushiDSP::speaker_models().front());

    const SushiDSP::ConeMotion motion = cone.move(2000.0);

    const Complex air = flow_by_force(cone, motion);
    const Complex coil = motion.by_pressure[SushiDSP::ConeModel::neck()];
    EXPECT_TRUE(TestSupport::is_within(
        TestSupport::measure_error(std::abs(air - coil) / std::abs(coil), 0.0, K_SOLVE_BOUND)));
}

TEST(Small_ConeModel, TheConeMovesAsOneAtAHundredHertz)
{
    const SushiDSP::ConeModel cone(SushiDSP::speaker_models().front());

    EXPECT_LT(widest_stray(cone.move(100.0)), K_ONE_DECIBEL);
}

TEST(Small_ConeModel, TheConeBreaksUpAtThreeKilohertz)
{
    const SushiDSP::ConeModel cone(SushiDSP::speaker_models().front());

    // Parts of a cone in break-up move against each other, so one strays by more than the speed.
    EXPECT_GT(widest_stray(cone.move(3000.0)), 1.0);
}

TEST_P(Small_ShippedCone, AnOctaveOverItsResonanceItMovesAsTheDataSheetsPiston)
{
    const SushiDSP::SpeakerModel& speaker = GetParam();
    const double hz = 2.0 * speaker.resonance_hz;
    const SushiDSP::ConeModel cone(speaker);

    const double flow = std::abs(flow_by_force(cone, cone.move(hz)));

    const double rigid = std::abs(rigid_speed(speaker, hz)) * speaker.cone_area_m2;
    EXPECT_NEAR(flow / rigid, 1.0, K_DATA_SHEET_BOUND);
}

INSTANTIATE_TEST_SUITE_P(Models, Small_ShippedCone, ::testing::ValuesIn(SushiDSP::speaker_models()),
                         [](const ::testing::TestParamInfo<SushiDSP::SpeakerModel>& row)
                         {
                             return std::string(row.param.id);
                         });
