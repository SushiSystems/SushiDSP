/**************************************************************************/
/* test_starter_pedal.cpp                                                 */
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
 * @file test_starter_pedal.cpp
 * @brief Tests the program a person starts from.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>

#include <gtest/gtest.h>

#include "starter_pedal.cpp"

namespace
{
    /// @brief Returns where the pedal settles under a steady voltage, with its knobs at their
    /// start.
    float settled(float input)
    {
        SushiDSP::Programs::Runner<StarterPedal> runner;
        float* const block = runner.prepare(192000.0);
        std::fill_n(block, 4096, input);
        runner.process(4096);
        return block[4095];
    }
} // namespace

TEST(Small_StarterPedal, AQuietSignalComesOutAtItsDriveAndItsLevel)
{
    // 20 dB of drive and 12 dB of level leave 8 dB.
    EXPECT_NEAR(settled(1.0e-4f), 1.0e-4f * std::pow(10.0f, 8.0f / 20.0f), 1.0e-8f);
}

TEST(Small_StarterPedal, ALoudSignalStopsAtItsLevel)
{
    EXPECT_NEAR(settled(10.0f), std::pow(10.0f, -12.0f / 20.0f), 1.0e-5f);
}
