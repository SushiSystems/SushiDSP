/**************************************************************************/
/* test_loaded_tone_stack.cpp                                             */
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
 * @file test_loaded_tone_stack.cpp
 * @brief Tests the loaded tone stack against the library's FMV stack and its volume pot.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/fmv_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>

#include "../sine_gain.hpp"

namespace
{
    constexpr double K_RATE = 96000.0;

    /// @brief How long the stack's slowest capacitor needs to settle, in seconds.
    constexpr double K_SETTLE_SECONDS = 0.4;

    /// @brief Returns the JMC 80's stack behind 38 kilohms with a 1 megohm volume pot.
    SushiDSP::LoadedToneStackComponents jmc_stack(SushiDSP::MiddleFeed feed)
    {
        SushiDSP::LoadedToneStackComponents parts{};
        parts.source = SushiDSP::FirstOrderImpedance::resistor(38000.0);
        parts.treble_farads = 470.0e-12;
        parts.slope_ohms = 33000.0;
        parts.bass_farads = 22.0e-9;
        parts.middle_farads = 22.0e-9;
        parts.treble_pot_ohms = 220.0e3;
        parts.bass_pot_ohms = 1.0e6;
        parts.middle_pot_ohms = 25000.0;
        parts.middle_feed = feed;
        parts.volume_pot_ohms = 1.0e6;
        parts.grid_farads = 1.0e-15;
        return parts;
    }

    /// @brief Returns the gain of the FMV stack with the same parts and the same load.
    double fmv_gain(float treble, float middle, float bass, double frequency_hz)
    {
        SushiDSP::FmvToneStack stack(K_RATE, SushiDSP::K_JMC80_TONE_STACK, {38000.0f, 1.0e6f});
        stack.set_treble(treble);
        stack.set_middle(middle);
        stack.set_bass(bass);
        return TestSupport::sine_gain(stack, K_RATE, frequency_hz, K_SETTLE_SECONDS);
    }

    /// @brief Returns the loaded stack's gain with the volume wide open.
    double loaded_gain(SushiDSP::MiddleFeed feed, double treble, double middle, double bass,
                       double frequency_hz)
    {
        SushiDSP::LoadedToneStack stack(K_RATE, jmc_stack(feed));
        stack.set_positions({treble, middle, bass, 1.0});
        return TestSupport::sine_gain(stack, K_RATE, frequency_hz, K_SETTLE_SECONDS);
    }
} // namespace

TEST(Medium_LoadedToneStack, AnOpenVolumePotLeavesTheFmvStacksResponse)
{
    for (const double frequency : {100.0, 600.0, 4000.0})
    {
        EXPECT_NEAR(loaded_gain(SushiDSP::MiddleFeed::TrackTop, 0.3, 0.6, 0.7, frequency) /
                        fmv_gain(0.3f, 0.6f, 0.7f, frequency),
                    1.0, 1.0e-3)
            << frequency;
    }
}

TEST(Medium_LoadedToneStack, AWiperFedMiddlePotAtItsTopIsTheWholeRheostat)
{
    EXPECT_NEAR(loaded_gain(SushiDSP::MiddleFeed::Wiper, 0.3, 1.0, 0.7, 600.0) /
                    fmv_gain(0.3f, 1.0f, 0.7f, 600.0),
                1.0, 1.0e-3);
}

TEST(Medium_LoadedToneStack, AWiperLegCutsTheTrebleAndItsRheostatGivesItBack)
{
    SushiDSP::LoadedToneStackComponents parts = jmc_stack(SushiDSP::MiddleFeed::TrackTop);
    parts.wiper_shunt_ohms = 1000.0;
    parts.wiper_shunt_farads = 4.7e-9;
    parts.wiper_shunt_pot_ohms = 1.0e6;
    SushiDSP::LoadedToneStack cut(K_RATE, parts);
    SushiDSP::LoadedToneStack given_back(K_RATE, parts);
    cut.set_positions({0.5, 0.5, 0.5, 1.0, 0.0});
    given_back.set_positions({0.5, 0.5, 0.5, 1.0, 1.0});

    EXPECT_LT(TestSupport::sine_gain(cut, K_RATE, 4000.0, 0.1),
              0.5 * TestSupport::sine_gain(given_back, K_RATE, 4000.0, 0.1));
}
