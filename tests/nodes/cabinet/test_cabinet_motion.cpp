/**************************************************************************/
/* test_cabinet_motion.cpp                                                */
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
 * @file test_cabinet_motion.cpp
 * @brief Tests a solved cabinet against the resonance of a speaker on a spring of air.
 * @author Mustafa Garip
 */

#include <cmath>
#include <complex>
#include <numeric>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_motion.hpp>
#include <SushiDSP/nodes/cabinet/cavity_model.hpp>
#include <SushiDSP/nodes/cabinet/cone_model.hpp>
#include <SushiDSP/nodes/cabinet/speaker_model.hpp>

#include "tolerance.hpp"

namespace
{
    namespace Acoustics = SushiDSP::Acoustics;

    /// @brief Bounds a resonance read off steps of 5.9 Hz near 120 Hz.
    constexpr double K_STEP_BOUND = 0.05;

    /// @brief Returns a 1x12 with that much of its back open.
    SushiDSP::CabinetBuild box(float opening)
    {
        SushiDSP::CabinetBuild build = SushiDSP::build_of(SushiDSP::CabinetLayout::OneByTwelve);
        build.back_opening = opening;
        return build;
    }

    /// @brief Returns the frequency under 300 Hz at which the coil draws the least current.
    double resonance_of(const SushiDSP::CabinetMotion& motion)
    {
        const std::vector<std::complex<double>>& currents = motion.speakers.front().currents;
        std::size_t least = 0;
        for (std::size_t at = 1; SushiDSP::bin_frequency(SushiDSP::solved_bins()[at]) < 300.0; ++at)
        {
            least = std::abs(currents[at]) < std::abs(currents[least]) ? at : least;
        }
        return SushiDSP::bin_frequency(SushiDSP::solved_bins()[least]);
    }

    /// @brief Returns the flow out of the back over the flow of the cone, at the solved step
    /// nearest above a frequency.
    double share_behind(const SushiDSP::CabinetMotion& motion, double hz)
    {
        std::size_t at = 0;
        while (SushiDSP::bin_frequency(SushiDSP::solved_bins()[at]) < hz)
        {
            ++at;
        }
        const auto total = [at](const std::vector<std::complex<double>>& flows, std::size_t count)
        {
            const auto first = flows.begin() + static_cast<std::ptrdiff_t>(at * count);
            return std::abs(std::accumulate(first, first + static_cast<std::ptrdiff_t>(count),
                                            std::complex<double>(0.0)));
        };
        const SushiDSP::SpeakerFlow& speaker = motion.speakers.front();
        return total(motion.patch_flows, motion.patches.size()) /
               total(speaker.flows, speaker.rings.size());
    }

    /// @brief Returns the cone of the speaker a 1x12 is built with.
    SushiDSP::ConeModel cone()
    {
        return SushiDSP::ConeModel(*SushiDSP::find_speaker_model(box(0.0f).speakers.front().model));
    }
} // namespace

TEST(Medium_CabinetMotion, AClosedBoxRaisesTheResonanceByTheSpringOfItsAir)
{
    const SushiDSP::ConeModel driver = cone();

    const double resonance = resonance_of(SushiDSP::solve_cabinet(box(0.0f), {&driver}));

    // Thiele and Small: f = fs sqrt(1 + rho c^2 S^2 / (K V)).
    const SushiDSP::SpeakerModel& speaker = driver.speaker();
    const double push = Acoustics::K_SOUND_SPEED * speaker.cone_area_m2;
    const double air =
        Acoustics::K_AIR_DENSITY * push * push / SushiDSP::CavityModel(box(0.0f), {}).volume_m3();
    const double expected =
        speaker.resonance_hz * std::sqrt(1.0 + air / speaker.suspension_stiffness());
    EXPECT_TRUE(
        TestSupport::is_within(TestSupport::measure_error(resonance / expected, 1.0, K_STEP_BOUND)))
        << resonance << " Hz against " << expected << " Hz";
}

TEST(Medium_CabinetMotion, AnOpenBackLeavesTheSpeakerBelowItsOwnResonance)
{
    const SushiDSP::ConeModel driver = cone();

    const double resonance = resonance_of(SushiDSP::solve_cabinet(box(1.0f), {&driver}));

    // The air in the open box adds to the moving mass and gives no spring.
    EXPECT_LT(resonance, driver.speaker().resonance_hz);
}

TEST(Medium_CabinetMotion, TheBasketKeepsTheTrebleFromTheBack)
{
    const SushiDSP::ConeModel driver = cone();

    const SushiDSP::CabinetMotion motion = SushiDSP::solve_cabinet(box(1.0f), {&driver});

    // The air behind the cone and in the windows is a second-order low-pass at about 1.6 kHz.
    EXPECT_LT(share_behind(motion, 6300.0), 0.25 * share_behind(motion, 63.0));
}

TEST(Medium_CabinetMotion, APlateInAPlaceMovesNoAir)
{
    const SushiDSP::ConeModel driver = cone();
    const SushiDSP::CabinetBuild build = SushiDSP::build_of(SushiDSP::CabinetLayout::TwoByTwelve);

    const SushiDSP::CabinetMotion motion = SushiDSP::solve_cabinet(build, {&driver, nullptr});

    EXPECT_EQ(motion.speakers.size(), 1u);
}
