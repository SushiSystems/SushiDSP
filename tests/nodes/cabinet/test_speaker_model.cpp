/**************************************************************************/
/* test_speaker_model.cpp                                                 */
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
 * @file test_speaker_model.cpp
 * @brief Tests the figures the computed speakers are described by.
 * @author Mustafa Garip
 */

#include <cmath>
#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/speaker_model.hpp>

#include "tolerance.hpp"

namespace
{
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Bounds a chain of a few double operations.
    constexpr double K_ROUNDING = 16.0 * TestSupport::unit_roundoff<double>();

    /// @brief Holds the loudness a maker publishes for the speaker a model is built from.
    struct LoudnessRow
    {
            const char* id;
            double decibels;
    };

    class Small_SpeakerLoudness : public ::testing::TestWithParam<LoudnessRow>
    {
    };

    /// @brief Returns the level at 1 m for 1 W into the coil's resistance, by the reference
    /// efficiency of Thiele and Small.
    double loudness_of(const SushiDSP::SpeakerModel& speaker)
    {
        constexpr double K_AIR = 1.2;
        constexpr double K_SOUND = 343.0;
        constexpr double K_ONE_WATT_DB = 112.2;
        const double push = speaker.motor_tm * speaker.cone_area_m2 / speaker.moving_mass_kg;
        const double efficiency =
            K_AIR / (2.0 * K_PI * K_SOUND) * push * push / speaker.resistance_ohm;
        return K_ONE_WATT_DB + 10.0 * std::log10(efficiency);
    }
} // namespace

TEST(Small_SpeakerModel, TheSuspensionBringsTheMovingMassToTheListedResonance)
{
    const SushiDSP::SpeakerModel& speaker = SushiDSP::speaker_models().front();

    const double resonance =
        std::sqrt(speaker.suspension_stiffness() / speaker.moving_mass_kg) / (2.0 * K_PI);

    EXPECT_TRUE(TestSupport::is_within(
        TestSupport::measure_error(resonance / speaker.resonance_hz, 1.0, K_ROUNDING)));
}

TEST(Small_SpeakerModel, ABlockedCoilRisesInImpedanceWithFrequency)
{
    const SushiDSP::SpeakerModel& speaker = SushiDSP::speaker_models().front();

    EXPECT_GT(std::abs(speaker.blocked_impedance(5000.0)),
              std::abs(speaker.blocked_impedance(500.0)));
}

TEST(Small_SpeakerModel, ANameNoSpeakerHasFindsNothing)
{
    EXPECT_EQ(SushiDSP::find_speaker_model("none"), nullptr);
}

TEST_P(Small_SpeakerLoudness, AModelIsAsLoudAsItsDataSheet)
{
    const SushiDSP::SpeakerModel* const speaker = SushiDSP::find_speaker_model(GetParam().id);

    // Data sheets round to whole decibels.
    ASSERT_NE(speaker, nullptr);
    EXPECT_NEAR(loudness_of(*speaker), GetParam().decibels, 0.5);
}

INSTANTIATE_TEST_SUITE_P(DataSheets, Small_SpeakerLoudness,
                         ::testing::Values(LoudnessRow{"vanguard60", 100.0},
                                           LoudnessRow{"arena75", 97.0},
                                           LoudnessRow{"onyx90", 99.0},
                                           LoudnessRow{"voyager300", 100.0}),
                         [](const ::testing::TestParamInfo<LoudnessRow>& row)
                         {
                             return std::string(row.param.id);
                         });
