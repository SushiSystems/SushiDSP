/**************************************************************************/
/* test_tuner.cpp                                                         */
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
 * @file test_tuner.cpp
 * @brief Checks how the tuner follows a note, holds it and lets it go.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cmath>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "pitch_tracker.hpp"
#include "tuner.hpp"

namespace
{
    constexpr double K_SAMPLE_RATE = 48000.0;
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Returns an input that plays a sine at a frequency; 0 is silence.
    Tuner::Listen playing(double frequency_hz)
    {
        return [frequency_hz](std::vector<float>& samples)
        {
            samples.resize(InputTap::K_WINDOW);
            for (std::size_t frame = 0; frame < samples.size(); ++frame)
            {
                const double time = static_cast<double>(frame) / K_SAMPLE_RATE;
                samples[frame] =
                    static_cast<float>(0.3 * std::sin(2.0 * K_PI * frequency_hz * time));
            }
        };
    }

    class Small_Tuner : public ::testing::Test
    {
        protected:
            void SetUp() override
            {
                tuner_.update(playing(110.0), K_SAMPLE_RATE, 0.0);
            }

            Tuner tuner_;
    };
} // namespace

TEST(Small_NewTuner, ATunerThatHeardNothingNamesNoNote)
{
    EXPECT_FALSE(Tuner().note().has_value());
}

TEST_F(Small_Tuner, APlayedStringIsNamed)
{
    ASSERT_TRUE(tuner_.note().has_value());
    EXPECT_EQ(tuner_.note()->name, "A");
    EXPECT_EQ(tuner_.note()->octave, 2);
}

TEST_F(Small_Tuner, AnotherStringTakesTheNoteOverAtOnce)
{
    tuner_.update(playing(196.0), K_SAMPLE_RATE, 0.1);
    ASSERT_TRUE(tuner_.note().has_value());
    EXPECT_EQ(tuner_.note()->name, "G");
}

TEST_F(Small_Tuner, ASmallDriftOfTheSameNoteIsSmoothed)
{
    tuner_.update(playing(111.0), K_SAMPLE_RATE, 0.1);
    EXPECT_GT(tuner_.frequency_hz(), 110.1);
    EXPECT_LT(tuner_.frequency_hz(), 110.9);
}

TEST_F(Small_Tuner, ANoteStaysAMomentAfterTheStringStops)
{
    tuner_.update(playing(0.0), K_SAMPLE_RATE, 1.0);
    ASSERT_TRUE(tuner_.note().has_value());
    EXPECT_EQ(tuner_.note()->name, "A");
}

TEST_F(Small_Tuner, ANoteIsLetGoLongAfterTheStringStops)
{
    tuner_.update(playing(0.0), K_SAMPLE_RATE, 2.0);
    EXPECT_FALSE(tuner_.note().has_value());
}

TEST_F(Small_Tuner, AResetForgetsTheNote)
{
    tuner_.reset();
    EXPECT_FALSE(tuner_.note().has_value());
}
