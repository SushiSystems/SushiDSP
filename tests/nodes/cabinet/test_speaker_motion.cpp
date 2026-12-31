/**************************************************************************/
/* test_speaker_motion.cpp                                                */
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
 * @file test_speaker_motion.cpp
 * @brief Tests the figures a driven speaker is followed with.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/speaker_motion.hpp>

namespace
{
    /// @brief Returns a 4x12 that carries 100 W.
    SushiDSP::CabinetBuild driven()
    {
        SushiDSP::CabinetBuild build = SushiDSP::build_of(SushiDSP::CabinetLayout::FourByTwelve);
        build.power_watts = 100.0f;
        return build;
    }
} // namespace

TEST(Small_SpeakerMotion, ACabinetWithoutPowerDrivesNoSpeaker)
{
    EXPECT_FALSE(
        SushiDSP::speaker_motion_of(SushiDSP::build_of(SushiDSP::CabinetLayout::FourByTwelve))
            .has_value());
}

TEST(Small_SpeakerMotion, ACabinetOfRecordedSpeakersDrivesNone)
{
    SushiDSP::CabinetBuild build = driven();
    build.speakers.assign(4, {"regent75", "one.wav", ""});

    EXPECT_FALSE(SushiDSP::speaker_motion_of(build).has_value());
}

TEST(Small_SpeakerMotion, FourSpeakersShareThePower)
{
    // 25 W into 8 ohms are 14.14 V, and 20 V at the sine's peak.
    EXPECT_DOUBLE_EQ(SushiDSP::speaker_motion_of(driven())->volts, 20.0);
}

TEST(Small_SpeakerMotion, AClosedBoxHoldsTheConeStifferThanAnOpenOne)
{
    SushiDSP::CabinetBuild open = driven();
    open.back_opening = 1.0f;

    EXPECT_GT(SushiDSP::speaker_motion_of(driven())->stiffness,
              SushiDSP::speaker_motion_of(open)->stiffness);
}
