/**************************************************************************/
/* test_bake_check.cpp                                                    */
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
 * @file test_bake_check.cpp
 * @brief Tests what is found when a piece of gear is baked.
 * @author Mustafa Garip
 */

#include <limits>
#include <map>
#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/blank_gear/blank_pedal.hpp>
#include <SushiDSP/session/gear_package/bake_check.hpp>

#include "support/in_memory_program.hpp"

namespace
{
    using SushiDSP::BakeVerdict;

    /// @brief Returns what the check finds in a blank pedal with a program.
    SushiDSP::BakeReport checked(std::shared_ptr<const SushiDSP::GearProgram> program,
                                 const std::map<std::string, float>& knobs = {})
    {
        return SushiDSP::check_gear(SushiDSP::blank_pedal_descriptor(),
                                    {{}, {{"pedal", std::move(program)}}}, knobs);
    }
} // namespace

TEST(Medium_BakeCheck, APedalThatPlaysPassesWithItsLoudness)
{
    const SushiDSP::BakeReport quiet = checked(TestSupport::scaling_program(0.1f));
    const SushiDSP::BakeReport loud = checked(TestSupport::scaling_program(1.0f));

    EXPECT_EQ(quiet.verdict, BakeVerdict::Passed);
    EXPECT_NEAR(loud.loudness_db - quiet.loudness_db, 20.0f, 0.01f);
    EXPECT_GT(loud.load, 0.0f);
}

TEST(Medium_BakeCheck, AnOutputThatRunsAwayIsFound)
{
    EXPECT_EQ(checked(TestSupport::scaling_program(1.0e6f)).verdict, BakeVerdict::NotFinite);
}

TEST(Medium_BakeCheck, AProgramThatBreaksOffIsFound)
{
    EXPECT_EQ(checked(TestSupport::writing_program(0.1f, false)).verdict,
              BakeVerdict::StoppedProgram);
}

TEST(Medium_BakeCheck, SilenceWhereTheKnobsStartIsFound)
{
    const auto level = TestSupport::knob_program({"level", "Level", "", 0.0f, 1.0f, 0.5f});

    EXPECT_EQ(checked(level).verdict, BakeVerdict::Passed);
    EXPECT_EQ(checked(level, {{"knob_1", 0.0f}}).verdict, BakeVerdict::Silent);
}
