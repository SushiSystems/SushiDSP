/**************************************************************************/
/* test_master_section.cpp                                                */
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
 * @file test_master_section.cpp
 * @brief Tests the shelves and the volume behind an open-loop power amplifier.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <optional>

#include <SushiDSP/foundation/circuits/amplifier/master_section.hpp>

#include "../sine_gain.hpp"

namespace
{
    constexpr double K_RATE = 48000.0;
    constexpr std::size_t K_MASTER = 0, K_PRESENCE = 1, K_DEEP = 2;
    constexpr float K_PRESENCE_DB = 9.0f, K_DEEP_DB = 10.0f;

    /// @brief How far a shelf's end may sit from its depth, in dB: the test's sine stands a
    /// decade away from the corner, where a shelf still lacks a few hundredths.
    constexpr double K_SHELF_END_DB = 0.2;

    /// @brief Presents a master section's block call one sample at a time.
    struct OneSample
    {
            SushiDSP::MasterSection& section;

            float process_sample(float input)
            {
                section.process(&input, 1);
                return input;
            }
    };

    /// @brief Returns a presence at 1 kHz, and a deep control at 200 Hz when asked for.
    SushiDSP::MasterSectionComponents parts(bool has_deep)
    {
        SushiDSP::MasterSectionComponents drawn{
            K_MASTER, {K_PRESENCE, 1000.0f, K_PRESENCE_DB}, std::nullopt};
        if (has_deep)
        {
            drawn.deep = SushiDSP::DeepControl{K_DEEP, 200.0f, K_DEEP_DB};
        }
        return drawn;
    }

    /// @brief Returns the gain in dB for one sine under one panel of master, presence and deep.
    double gain_db(bool has_deep, const float (&panel)[3], double frequency_hz)
    {
        SushiDSP::MasterSection section(K_RATE, parts(has_deep));
        section.apply_knobs(SushiDSP::PanelValues(panel));
        OneSample stage{section};
        return 20.0 * std::log10(TestSupport::sine_gain(stage, K_RATE, frequency_hz, 0.2));
    }
} // namespace

TEST(Small_MasterSection, TheMasterVolumeIsItsDecibels)
{
    EXPECT_NEAR(gain_db(false, {-6.0f, 0.5f, 0.0f}, 1000.0), -6.0, 1.0e-3);
}

TEST(Small_MasterSection, ThePresenceLiftsAndCutsTheTopByItsDepth)
{
    EXPECT_NEAR(gain_db(false, {0.0f, 1.0f, 0.0f}, 12000.0), K_PRESENCE_DB, K_SHELF_END_DB);
    EXPECT_NEAR(gain_db(false, {0.0f, 0.0f, 0.0f}, 12000.0), -K_PRESENCE_DB, K_SHELF_END_DB);
}

TEST(Small_MasterSection, TheDeepControlLiftsTheBottomByItsDepth)
{
    EXPECT_NEAR(gain_db(true, {0.0f, 0.5f, 1.0f}, 20.0), K_DEEP_DB, K_SHELF_END_DB);
}

TEST(Small_MasterSection, WithoutADeepControlItsKnobDoesNothing)
{
    EXPECT_NEAR(gain_db(false, {0.0f, 0.5f, 1.0f}, 20.0), 0.0, 1.0e-3);
}

TEST(Small_MasterSection, ResetForgetsWhatWasPlayed)
{
    SushiDSP::MasterSection section(K_RATE, parts(true));
    const float panel[3] = {0.0f, 1.0f, 1.0f};
    section.apply_knobs(SushiDSP::PanelValues(panel));
    float played[2] = {1.0f, 1.0f};
    section.process(played, 2);

    section.reset();
    float silence = 0.0f;
    section.process(&silence, 1);

    EXPECT_EQ(silence, 0.0f);
}
