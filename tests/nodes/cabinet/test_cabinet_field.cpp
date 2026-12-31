/**************************************************************************/
/* test_cabinet_field.cpp                                                 */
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
 * @file test_cabinet_field.cpp
 * @brief Tests what a microphone hears of one small source on a box.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_field.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_motion.hpp>

#include "tolerance.hpp"

namespace
{
    using Complex = std::complex<double>;
    using SushiDSP::CapsuleKind;
    using SushiDSP::ComputedMicrophone;
    namespace Acoustics = SushiDSP::Acoustics;

    /// @brief Bounds the law of a source in a wall 1 cm away, where the sphere's bend is 3 %, and a
    /// patch against a finer cut of it.
    constexpr double K_NEAR_BOUND = 0.05;

    /// @brief Returns a 1x12.
    SushiDSP::CabinetBuild box()
    {
        return SushiDSP::build_of(SushiDSP::CabinetLayout::OneByTwelve);
    }

    /// @brief Returns a cabinet in which one spot in the middle of the baffle moves 1 cubic metre
    /// a second.
    SushiDSP::CabinetMotion spot()
    {
        SushiDSP::SpeakerFlow flow;
        flow.place = {0.0, 0.0};
        flow.rings = {{0.0001, 0.0, 1.0e-6}};
        flow.flows.assign(SushiDSP::solved_bins().size(), Complex(1.0));
        flow.currents = flow.flows;
        SushiDSP::CabinetMotion motion;
        motion.speakers = {flow};
        return motion;
    }

    /// @brief Returns a microphone on the axis.
    ComputedMicrophone on_axis(float distance_mm, CapsuleKind capsule = CapsuleKind::Pressure)
    {
        ComputedMicrophone microphone;
        microphone.offset_mm = 0.0f;
        microphone.distance_mm = distance_mm;
        microphone.capsule = capsule;
        return microphone;
    }

    /// @brief Returns a cabinet in which the middle 14 cm of the back moves 1 cubic metre a
    /// second, cut into that many patches a side.
    SushiDSP::CabinetMotion square(std::size_t cuts)
    {
        const std::size_t count = cuts * cuts;
        const double side = 0.14 / static_cast<double>(cuts);
        const auto middle = [side](std::size_t step)
        {
            return (static_cast<double>(step) + 0.5) * side - 0.07;
        };
        SushiDSP::CabinetMotion motion;
        for (std::size_t patch = 0; patch < count; ++patch)
        {
            motion.patches.push_back({middle(patch % cuts), middle(patch / cuts), side, side});
        }
        motion.patch_flows.assign(SushiDSP::solved_bins().size() * count,
                                  Complex(1.0 / static_cast<double>(count)));
        return motion;
    }

    /// @brief Returns the spectrum of an impulse that late.
    std::vector<Complex> late_impulse(double delay_s)
    {
        std::vector<Complex> spectrum;
        for (const std::size_t bin : SushiDSP::solved_bins())
        {
            spectrum.push_back(
                std::polar(1.0, -2.0 * Acoustics::K_PI * delay_s * SushiDSP::bin_frequency(bin)));
        }
        return spectrum;
    }

    /// @brief Returns the level a microphone hears the spot at, at the solved step nearest above
    /// a frequency.
    double level_at(const ComputedMicrophone& microphone, double hz,
                    const SushiDSP::CabinetMotion& motion = spot())
    {
        const std::vector<std::size_t>& bins = SushiDSP::solved_bins();
        const auto at = std::find_if(bins.begin(), bins.end(),
                                     [hz](std::size_t bin)
                                     {
                                         return SushiDSP::bin_frequency(bin) >= hz;
                                     });
        const std::vector<Complex> heard = SushiDSP::hear_cabinet(box(), motion, microphone);
        return std::abs(heard[static_cast<std::size_t>(at - bins.begin())]) /
               SushiDSP::bin_frequency(*at);
    }
} // namespace

TEST(Small_CabinetField, CloseToTheBaffleASourceIsHeardAsInAWall)
{
    const double heard = level_at(on_axis(10.0f), 1000.0);

    // p / f = rho / r for a flow of one into half of space.
    EXPECT_TRUE(TestSupport::is_within(
        TestSupport::measure_error(heard * 0.01 / Acoustics::K_AIR_DENSITY, 1.0, K_NEAR_BOUND)))
        << heard;
}

TEST(Small_CabinetField, AMicrophoneCloseBehindHearsAPatchAsTheSmallOnesItIsMadeOf)
{
    ComputedMicrophone behind = on_axis(50.0f);
    behind.behind = true;

    const double whole = level_at(behind, 2000.0, square(1));
    const double cut = level_at(behind, 2000.0, square(4));

    EXPECT_TRUE(TestSupport::is_within(TestSupport::measure_error(whole / cut, 1.0, K_NEAR_BOUND)))
        << whole / cut;
}

TEST(Small_CabinetField, AGradientCapsuleBringsTheLowEndUpCloseToASource)
{
    const double low =
        level_at(on_axis(50.0f, CapsuleKind::Gradient), 100.0) / level_at(on_axis(50.0f), 100.0);
    const double high =
        level_at(on_axis(50.0f, CapsuleKind::Gradient), 5000.0) / level_at(on_axis(50.0f), 5000.0);

    // The proximity effect of a spherical wave is sqrt(1 + 1 / (kr)^2): 10.9 against 1.02.
    EXPECT_GT(low, 8.0 * high);
}

TEST(Small_CabinetField, TheBoxHidesItsFrontFromBehindAtHighFrequencies)
{
    ComputedMicrophone behind = on_axis(300.0f);
    behind.behind = true;

    EXPECT_LT(level_at(behind, 5000.0), 0.25 * level_at(behind, 100.0));
}

TEST(Small_CabinetField, EitherSideOfASingleSpeakerSoundsAlike)
{
    ComputedMicrophone microphone;
    microphone.offset_mm = 60.0f;
    microphone.angle_deg = 20.0f;
    microphone.capsule = SushiDSP::CapsuleKind::Cardioid;
    ComputedMicrophone mirrored = microphone;
    mirrored.offset_mm = -60.0f;
    mirrored.angle_deg = -20.0f;

    // The box and its one speaker are the same seen in a mirror.
    EXPECT_NEAR(level_at(mirrored, 3000.0) / level_at(microphone, 3000.0), 1.0, 1.0e-9);
}

TEST(Small_CabinetField, AFlatSpectrumWithADelayIsAnImpulseThatLate)
{
    constexpr double K_DELAY_S = 100.0 / SushiDSP::K_COMPUTED_RATE;

    const std::vector<float> response = SushiDSP::response_of(late_impulse(K_DELAY_S), K_DELAY_S);

    const auto loudest = std::max_element(response.begin(), response.end());
    EXPECT_EQ(loudest - response.begin(), 100);
}

TEST(Small_CabinetField, AMicrophoneIsAsFarFromASpeakerAsPythagorasSays)
{
    ComputedMicrophone microphone;
    microphone.offset_mm = 30.0f;
    microphone.distance_mm = 40.0f;

    const double distance = SushiDSP::distance_to_speaker(box(), microphone, 0);

    // Three, four, five; the settings are floats.
    EXPECT_TRUE(TestSupport::is_within(
        TestSupport::measure_error(distance, 0.05, 4.0 * TestSupport::unit_roundoff<float>())));
}
