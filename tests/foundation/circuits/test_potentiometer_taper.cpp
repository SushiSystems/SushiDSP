/**************************************************************************/
/* test_potentiometer_taper.cpp                                           */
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
 * @file test_potentiometer_taper.cpp
 * @brief Tests the electrical position of an audio-taper pot.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

namespace
{
    /// @brief Returns how many of 100 equal steps of the shaft do not raise the position.
    int steps_that_do_not_rise()
    {
        int count = 0;
        for (int step = 1; step <= 100; ++step)
        {
            count += SushiDSP::audio_taper_position(0.01 * step) >
                             SushiDSP::audio_taper_position(0.01 * (step - 1))
                         ? 0
                         : 1;
        }
        return count;
    }
} // namespace

TEST(Small_PotentiometerTaper, AudioTaperIsClosedAtRestAndOpenAtItsStop)
{
    EXPECT_DOUBLE_EQ(SushiDSP::audio_taper_position(0.0), 0.0);
    EXPECT_DOUBLE_EQ(SushiDSP::audio_taper_position(1.0), 1.0);
}

TEST(Small_PotentiometerTaper, AudioTaperPassesItsMidpointFractionAtHalfRotation)
{
    for (const double midpoint : {0.05, 0.15, 0.3})
    {
        EXPECT_NEAR(SushiDSP::audio_taper_position(0.5, midpoint), midpoint, 1.0e-12) << midpoint;
    }
}

TEST(Small_PotentiometerTaper, AudioTaperRisesOverTheWholeRotation)
{
    EXPECT_EQ(steps_that_do_not_rise(), 0);
}
