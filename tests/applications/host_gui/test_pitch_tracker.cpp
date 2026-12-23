/**************************************************************************/
/* test_pitch_tracker.cpp                                                 */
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
 * @file test_pitch_tracker.cpp
 * @brief Checks the pitch the tuner hears, the note it names and how long it holds it.
 * @author Mustafa Garip & Sushi Systems
 */

#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "pitch_tracker.hpp"

namespace
{
    constexpr double K_SAMPLE_RATE = 48000.0;
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Holds the widest miss a tuner may show, in cents; people hear five.
    constexpr double K_CENTS = 1.0;

    /// @brief Builds a plucked string's steady part: a fundamental and three overtones, the
    /// second one louder than the fundamental, as a wound string on a bridge pickup has.
    std::vector<float> string_at(double frequency_hz)
    {
        constexpr std::array<double, 4> K_LEVELS = {0.20, 0.30, 0.12, 0.08};
        std::vector<float> samples(InputTap::K_WINDOW);
        for (std::size_t frame = 0; frame < samples.size(); ++frame)
        {
            const double time = static_cast<double>(frame) / K_SAMPLE_RATE;
            double sum = 0.0;
            for (std::size_t partial = 0; partial < K_LEVELS.size(); ++partial)
            {
                const double order = static_cast<double>(partial + 1);
                sum += K_LEVELS[partial] * std::sin(2.0 * K_PI * order * frequency_hz * time);
            }
            samples[frame] = static_cast<float>(sum);
        }
        return samples;
    }

    /// @brief Returns how far one frequency is above another, in cents.
    double cents_between(double frequency_hz, double reference_hz)
    {
        return 1200.0 * std::log2(frequency_hz / reference_hz);
    }

    /// @brief Holds an open string and its equal-tempered frequency.
    struct StringRow
    {
            const char* name;    ///< Holds the note's letter.
            int octave;          ///< Holds the octave.
            double frequency_hz; ///< Holds 440 * 2^(n/12) for its n semitones from A4.
    };

    class Small_OpenString : public ::testing::TestWithParam<StringRow>
    {
    };
} // namespace

TEST_P(Small_OpenString, ItsPitchIsFoundWithinACent)
{
    const std::optional<double> heard =
        detect_pitch(string_at(GetParam().frequency_hz), K_SAMPLE_RATE);

    ASSERT_TRUE(heard.has_value());
    EXPECT_LT(std::fabs(cents_between(*heard, GetParam().frequency_hz)), K_CENTS);
}

TEST_P(Small_OpenString, ItsFrequencyIsNamedAsItsNote)
{
    const Note note = nearest_note(GetParam().frequency_hz);

    EXPECT_EQ(note.name, GetParam().name);
    EXPECT_EQ(note.octave, GetParam().octave);
    EXPECT_LT(std::fabs(note.cents), 0.1);
}

INSTANTIATE_TEST_SUITE_P(Strings, Small_OpenString,
                         ::testing::Values(StringRow{"B", 1, 61.7354}, StringRow{"E", 2, 82.4069},
                                           StringRow{"A", 2, 110.0}, StringRow{"D", 3, 146.8324},
                                           StringRow{"G", 3, 195.9977}, StringRow{"B", 3, 246.9417},
                                           StringRow{"E", 4, 329.6276}));

TEST(Small_PitchTracker, SilenceHasNoPitch)
{
    EXPECT_FALSE(
        detect_pitch(std::vector<float>(InputTap::K_WINDOW, 0.0f), K_SAMPLE_RATE).has_value());
}

TEST(Small_PitchTracker, AFrequencyAboveItsNoteReadsPositiveCents)
{
    // 441 Hz is 1200 log2(441 / 440) = 3.93 cents above A4.
    const Note note = nearest_note(441.0);

    EXPECT_EQ(note.name, "A");
    EXPECT_NEAR(note.cents, 3.93, 0.01);
}

TEST(Small_PitchTracker, TheTapReturnsTheLatestSamplesOldestFirst)
{
    InputTap tap;
    std::vector<float> ramp(InputTap::K_WINDOW + 100);
    for (std::size_t index = 0; index < ramp.size(); ++index)
    {
        ramp[index] = static_cast<float>(index);
    }

    tap.write(ramp.data(), static_cast<std::uint32_t>(ramp.size()));
    std::vector<float> latest;
    tap.latest(latest);

    ASSERT_EQ(latest.size(), InputTap::K_WINDOW);
    EXPECT_EQ(latest.front(), 100.0f);
    EXPECT_EQ(latest.back(), ramp.back());
}
