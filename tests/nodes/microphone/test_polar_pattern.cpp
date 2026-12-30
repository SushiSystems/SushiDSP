/**************************************************************************/
/* test_polar_pattern.cpp                                                 */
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
 * @file test_polar_pattern.cpp
 * @brief Tests the table of the polar patterns: shares, words and parameter values.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <vector>

#include <SushiDSP/nodes/microphone/polar_pattern.hpp>

namespace
{
    using SushiDSP::PolarPattern;

    /// @brief Holds one pattern, the word presets write and the share a of
    /// P(theta) = a + (1 - a) cos(theta) its name stands for.
    struct PatternRow
    {
            const char* name;
            PolarPattern pattern;
            const char* key;
            double share;
    };

    const std::vector<PatternRow> K_ROWS{
        {"Omni", PolarPattern::Omni, "omni", 1.0},
        {"Cardioid", PolarPattern::Cardioid, "cardioid", 0.5},
        {"Supercardioid", PolarPattern::Supercardioid, "supercardioid", 0.366},
        {"FigureEight", PolarPattern::FigureEight, "figure_eight", 0.0}};
} // namespace

class Small_PolarPattern : public ::testing::TestWithParam<PatternRow>
{
};

TEST_P(Small_PolarPattern, HasTheShareItsNameStandsFor)
{
    EXPECT_EQ(SushiDSP::polar_pattern_figures(GetParam().pattern).pressure_share, GetParam().share);
}

TEST_P(Small_PolarPattern, IsFoundByTheWordPresetsHold)
{
    EXPECT_STREQ(SushiDSP::polar_pattern_figures(GetParam().pattern).key, GetParam().key);
    EXPECT_EQ(SushiDSP::find_polar_pattern(GetParam().key), GetParam().pattern);
}

TEST_P(Small_PolarPattern, StandsInTheListOfNamesWhereParametersCountIt)
{
    EXPECT_STREQ(SushiDSP::polar_pattern_names()[static_cast<std::size_t>(GetParam().pattern)],
                 SushiDSP::polar_pattern_figures(GetParam().pattern).name);
}

INSTANTIATE_TEST_SUITE_P(Patterns, Small_PolarPattern, ::testing::ValuesIn(K_ROWS),
                         [](const ::testing::TestParamInfo<PatternRow>& info)
                         {
                             return std::string(info.param.name);
                         });

TEST(Small_PolarPatternTable, AParameterIsRoundedToAPatternAndHeldInsideThem)
{
    EXPECT_EQ(SushiDSP::polar_pattern_from(1.6f), PolarPattern::Supercardioid);
    EXPECT_EQ(SushiDSP::polar_pattern_from(9.0f), PolarPattern::FigureEight);
    EXPECT_EQ(SushiDSP::polar_pattern_from(-2.0f), PolarPattern::Omni);
}

TEST(Small_PolarPatternTable, AnotherWordNamesNoPattern)
{
    EXPECT_FALSE(SushiDSP::find_polar_pattern("shotgun").has_value());
}
