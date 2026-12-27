/**************************************************************************/
/* test_blank_panels.cpp                                                  */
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
 * @file test_blank_panels.cpp
 * @brief Tests the fronts of the gear people write from nothing.
 * @author Mustafa Garip
 */

#include <cmath>
#include <cstddef>
#include <string>
#include <tuple>
#include <vector>

#include <gtest/gtest.h>

#include "ui/blank_panels.hpp"

namespace
{
    constexpr const char* K_PEDAL = "sushidsp.blank_pedal";
    constexpr const char* K_AMPLIFIER = "sushidsp.blank_amplifier";

    /// @brief Counts the pairs of knobs that touch.
    std::size_t touching(const std::vector<ui::ControlPlacement>& controls)
    {
        std::size_t count = 0;
        for (std::size_t first = 0; first < controls.size(); ++first)
        {
            for (std::size_t second = first + 1; second < controls.size(); ++second)
            {
                const float across = controls[first].centre.x - controls[second].centre.x;
                const float down = controls[first].centre.y - controls[second].centre.y;
                const bool apart =
                    std::hypot(across, down) >= controls[first].size + controls[second].size;
                count += apart ? 0u : 1u;
            }
        }
        return count;
    }

    /// @brief Counts the knobs whose word is not on the front.
    std::size_t cut_off(const ui::PanelDescriptor& panel)
    {
        std::size_t count = 0;
        for (const ui::ControlPlacement& control : panel.controls)
        {
            const bool within = control.centre.y - control.size >= panel.plate_y &&
                                control.caption_y <= panel.size.y;
            count += within ? 0u : 1u;
        }
        return count;
    }

    /// @brief Hands each case a product and a number of knobs.
    class Small_BlankPanel : public ::testing::TestWithParam<std::tuple<const char*, std::size_t>>
    {
    };
} // namespace

TEST(Small_BlankPanels, AKnobCarriesTheWordOfTheCodeAndTurnsTheParameterOfItsPlace)
{
    const ui::PanelDescriptor panel = ui::blank_panel(K_PEDAL, {"Gain", "Tone"});

    ASSERT_EQ(panel.controls.size(), 2u);
    EXPECT_EQ(panel.controls[1].caption, "Tone");
    EXPECT_STREQ(panel.controls[1].param_id, "knob_2");
}

TEST(Small_BlankPanels, OnlyTheBlankProductsAreBlank)
{
    EXPECT_TRUE(ui::is_blank_gear(K_PEDAL));
    EXPECT_TRUE(ui::is_blank_gear(K_AMPLIFIER));
    EXPECT_FALSE(ui::is_blank_gear("sushidsp.jmc80"));
}

TEST_P(Small_BlankPanel, ItsKnobsStandApartOnTheFront)
{
    const auto& [product, count] = GetParam();

    const ui::PanelDescriptor panel =
        ui::blank_panel(product, std::vector<std::string>(count, "Word"));

    EXPECT_EQ(panel.controls.size(), count);
    EXPECT_EQ(touching(panel.controls), 0u);
    EXPECT_EQ(cut_off(panel), 0u);
}

INSTANTIATE_TEST_SUITE_P(Counts, Small_BlankPanel,
                         ::testing::Combine(::testing::Values(K_PEDAL, K_AMPLIFIER),
                                            ::testing::Values<std::size_t>(0, 1, 3, 5, 8, 9, 13,
                                                                           16)),
                         [](const auto& row)
                         {
                             const std::string product = std::get<0>(row.param);
                             const std::string count = std::to_string(
                                 static_cast<std::size_t>(std::get<1>(row.param)));
                             return product.substr(product.find('.') + 1) + "_" + count;
                         });
