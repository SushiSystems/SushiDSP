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
 * @brief Golden-vector regression tests for the Hv4 node.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/hv4/hv4.hpp>
#include <SushiDSP/foundation/golden_compare/golden_file.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>

#include "support/amplifier_goldens.hpp"

namespace
{
    constexpr std::uint32_t K_BLOCK = 256u;

    /// @brief The residual, in dB against the golden file, a render may reach.
    /// Characterized: the golden is the code's own output, so the bound only has to cover the
    /// last-bit differences between builds that the saturating chain amplifies; -80 dB is the
    /// bound the golden tests of every node use. A missing or short file reads 0 dB and fails.
    constexpr double K_GOLDEN_RESIDUAL_BOUND_DB = -80.0;

    /// @brief Names a golden file and the rate it was rendered at.
    struct GoldenRow
    {
            const char* file;
            double sample_rate;
    };

    const GoldenRow K_GOLDEN_ROWS[] = {{"hv4_48k", 48000.0}, {"hv4_96k", 96000.0}};

    /// @brief Renders one second of the amp at the knob positions the snapshot pins.
    ///
    /// Every knob is set before the render prepares the node, so the smoothers snap and the file
    /// holds the settled amp.
    /// @param sample_rate Rate to render at.
    /// @return sample_rate samples of output.
    std::vector<float> render_hv4(double sample_rate)
    {
        SushiDSP::Hv4 node;
        node.set_parameter_for_control_thread("gain", 0.6f);
        node.set_parameter_for_control_thread("bass", 0.5f);
        node.set_parameter_for_control_thread("middle", 0.5f);
        node.set_parameter_for_control_thread("treble", 0.6f);
        node.set_parameter_for_control_thread("volume", 0.5f);
        node.set_parameter_for_control_thread("deep", 0.5f);
        node.set_parameter_for_control_thread("presence", 0.5f);
        node.set_parameter_for_control_thread("master", 0.0f);
        return SushiDSP::measure::render(node, SushiDSP::golden::stimulus(sample_rate), sample_rate,
                                         K_BLOCK);
    }
} // namespace

/// @brief Tests that the render at each rate matches its golden file within the bound.
/// @see tests/nodes/hv4/test_hv4/README.md
TEST(Medium_Hv4, Hv4GoldenFileMatchesAtEachRate)
{
    for (const GoldenRow& row : K_GOLDEN_ROWS)
    {
        EXPECT_LE(SushiDSP::golden::compare_or_regenerate(SUSHIDSP_GOLDEN_DIR, row.file,
                                                          render_hv4(row.sample_rate)),
                  K_GOLDEN_RESIDUAL_BOUND_DB)
            << row.file;
    }
}

/// @brief Holds one golden file of the HV-4's channels 1, 2 and 4.
class Medium_Hv4Golden : public ::testing::TestWithParam<TestSupport::GoldenPanel>
{
};

TEST_P(Medium_Hv4Golden, ThePanelMatchesItsFile)
{
    EXPECT_LE(TestSupport::golden_residual_db(SushiDSP::hv4_descriptor(), SUSHIDSP_GOLDEN_DIR,
                                              GetParam()),
              TestSupport::K_GOLDEN_RESIDUAL_BOUND_DB);
}

INSTANTIATE_TEST_SUITE_P(
    Files, Medium_Hv4Golden,
    ::testing::Values(TestSupport::GoldenPanel{"hv4_ch1_48k", 48000.0, {{"channel", 0.0f}}},
                      TestSupport::GoldenPanel{"hv4_ch2_48k", 48000.0, {{"channel", 1.0f}}},
                      TestSupport::GoldenPanel{"hv4_ch4_48k", 48000.0, {{"channel", 3.0f}}}),
    TestSupport::golden_name);
