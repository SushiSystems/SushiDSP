/**************************************************************************/
/* test_output.cpp                                                        */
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
 * @file test_output.cpp
 * @brief Tests the TubeDreamer node against its golden files and its alias-floor regression floor.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/core/calibration.hpp>
#include <SushiDSP/foundation/golden_compare/golden_file.hpp>
#include <SushiDSP/foundation/signal_measure/alias_floor.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>
#include <SushiDSP/nodes/tubedreamer/tube_dreamer.hpp>

namespace
{
    constexpr std::uint32_t K_BLOCK = 256u;

    /// @brief The residual, in dB against the golden file, a render may reach.
    /// Characterized: the golden is the code's own output, so the bound only has to cover the
    /// last-bit differences between builds that the clipping chain amplifies; -80 dB is the
    /// bound the golden tests of every node use. A missing or short file reads 0 dB and fails.
    constexpr double K_GOLDEN_RESIDUAL_BOUND_DB = -80.0;

    /// @brief The alias floor the pedal may not exceed at drive 1, in dB. Characterized: the
    /// measured floor is -18.6 dB (README) with 1 dB of slack.
    constexpr double K_ALIAS_FLOOR_BOUND_DB = -17.6;

    /// @brief The tone the alias-floor sweep reads worst at, in Hz: the 13th harmonic of 15 kHz folds
    /// about the 4x domain's 192 kHz to 3 kHz (README).
    constexpr double K_ALIAS_WORST_TONE_HZ = 15000.0;

    /// @brief Sets the knob positions the alias floor is characterized at: drive 1 and tone 0.5.
    /// @param node The pedal to set.
    void set_alias_floor_knobs(SushiDSP::TubeDreamer& node)
    {
        node.set_drive(1.0f);
        node.set_tone(0.5f);
    }

    /// @brief Lists the tones of the 1 to 20 kHz sweep in Hz, but the worst one, which has its own test.
    std::vector<double> sweep_tones()
    {
        std::vector<double> tones;
        for (double tone_hz = 1000.0; tone_hz <= 20000.0; tone_hz += 1000.0)
        {
            if (tone_hz != K_ALIAS_WORST_TONE_HZ)
            {
                tones.push_back(tone_hz);
            }
        }
        return tones;
    }

    /// @brief Names a tone for the test names.
    std::string tone_name(const ::testing::TestParamInfo<double>& info)
    {
        return "Tone" + std::to_string(static_cast<std::size_t>(info.param)) + "Hz";
    }

    /// @brief Names a golden file and the rate it was rendered at.
    struct GoldenRow
    {
            const char* file;
            double sample_rate;
    };

    const GoldenRow K_GOLDEN_ROWS[] = {{"tube_dreamer_48k", 48000.0}, {"tube_dreamer_96k", 96000.0}};

    /// @brief Renders one second of the pedal at the knob positions the snapshot pins.
    ///
    /// Every knob is set before the render prepares the node, so the smoothers snap and the file
    /// holds the settled pedal.
    /// @param sample_rate Rate to render at.
    /// @return sample_rate samples of output.
    std::vector<float> render_tube_dreamer(double sample_rate)
    {
        SushiDSP::TubeDreamer node;
        node.set_drive(0.6f);
        node.set_tone(0.4f);
        node.set_level(SushiDSP::gain_to_decibels(0.8f / SushiDSP::TubeDreamer::K_LEVEL_UNITY_GAIN));
        return SushiDSP::measure::render(node, SushiDSP::golden::stimulus(sample_rate), sample_rate, K_BLOCK);
    }
} // namespace

/// @brief Tests that the render at each rate matches its golden file within the bound.
/// @see tests/nodes/tubedreamer/test_tube_dreamer/README.md
TEST(Medium_TubeDreamer, TubeDreamerGoldenFileMatchesAtEachRate)
{
    for (const GoldenRow& row : K_GOLDEN_ROWS)
    {
        EXPECT_LE(SushiDSP::golden::compare_or_regenerate(SUSHIDSP_GOLDEN_DIR, row.file, render_tube_dreamer(row.sample_rate)),
                  K_GOLDEN_RESIDUAL_BOUND_DB)
            << row.file;
    }
}

/// @brief Runs one tone of the 1 to 20 kHz sweep per case.
class Medium_TubeDreamerAliasSweep : public ::testing::TestWithParam<double>
{
};

/// @brief Tests that no tone of the sweep reads an alias line over the floor.
/// @see tests/nodes/tubedreamer/test_tube_dreamer/README.md
TEST_P(Medium_TubeDreamerAliasSweep, TubeDreamerAliasFloorDoesNotRegress)
{
    // The floor is the measured -18.6 dB with 1 dB of slack. See tests/nodes/tubedreamer/test_tube_dreamer/README.md.
    SushiDSP::TubeDreamer node;
    set_alias_floor_knobs(node);
    EXPECT_LE(SushiDSP::measure::alias_floor_at_tone(node, 48000.0, GetParam()), K_ALIAS_FLOOR_BOUND_DB);
}

INSTANTIATE_TEST_SUITE_P(Tones, Medium_TubeDreamerAliasSweep, ::testing::ValuesIn(sweep_tones()),
                         tone_name);

/// @brief Tests the one tone of the sweep that reads worst.
/// @see tests/nodes/tubedreamer/test_tube_dreamer/README.md
TEST(Medium_TubeDreamer, TubeDreamerAliasFloorAtItsWorstToneDoesNotRegress)
{
    // 13 x 15000 Hz - 192000 Hz = 3000 Hz is the sweep's worst line. See tests/nodes/tubedreamer/test_tube_dreamer/README.md.
    SushiDSP::TubeDreamer node;
    set_alias_floor_knobs(node);
    EXPECT_LE(SushiDSP::measure::alias_floor_at_tone(node, 48000.0, K_ALIAS_WORST_TONE_HZ), K_ALIAS_FLOOR_BOUND_DB);
}
